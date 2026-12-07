#include "supplier.h"
#include "undo_stack.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>


static SupplierNode * root = NULL;
static int next_id = 1;

static SupplierNode *create_node(const Supplier *s)
{
    if (!s) return NULL;

    SupplierNode *node = calloc(1, sizeof *node);
    if (!node) return NULL;

    node->data = *s;
    node->left = NULL;
    node->right = NULL;
    return node;
}

// static void free_deliveries(ListDel *head)
// {
//     while (head) {
//         ListDel *next = (ListDel *)head->next;
//         free(head);
//         head = next;
//     }
// }

SupplierNode *supplier_insert(SupplierNode *root, const Supplier *s, int type) //type 1 regular insert type 2 loading a file
{
    if (!s) return root;

    if (!root) {
        return create_node(s);
    }

    if (s->id < root->data.id) {
        root->left = supplier_insert(root->left, s, type);
    } else if (s->id > root->data.id) {
        root->right = supplier_insert(root->right, s, type);
    } else { 
        root->data = *s;
    }

    return root;
}



static int private_supplier_count(const SupplierNode* root){
    if (!root) {
        return 0;
    }

    return 1 + private_supplier_count(root->left) + private_supplier_count(root->right);
}


int supplier_count(void){
    return private_supplier_count(root);
}

SupplierNode *supplier_search(SupplierNode *root, int id)
{
    SupplierNode *curr = root;
    while (curr) {
        if (id == curr->data.id) {
            return curr;
        }
        curr = (id < curr->data.id) ? curr->left : curr->right;
    }
    return NULL;
}

SupplierNode *supplier_min(SupplierNode *root)
{
    if (!root) return NULL;
    SupplierNode *curr = root;
    while (curr->left) {
        curr = curr->left;
    }
    return curr;
}

SupplierNode *supplier_max(SupplierNode *root)
{
    if (!root) return NULL;
    SupplierNode *curr = root;
    while (curr->right) {
        curr = curr->right;
    }
    return curr;
}

int supplier_delete(SupplierNode **root, int id, int type)
{
    if (!root || !*root) return ERR_NOT_FOUND;

    if (id < (*root)->data.id) {
        return supplier_delete(&(*root)->left, id, type);
    }
    if (id > (*root)->data.id) {
        return supplier_delete(&(*root)->right, id, type);
    }

    /* Target node found: refuse deletion if supplier has deliveries */
    if ((*root)->data.nbDelivery > 0) {
        return ERR_STATE;
    }

    SupplierNode *target = *root;
    Supplier sup = (*root)->data;
    if (type==1) empiler(DELETE, (undo_stack_data){ .s = sup }, SUPPLIER);


    /* Case 0 or 1 child */
    if (!target->left) {
        *root = target->right;
        free(target);
        return OK;
    }
    if (!target->right) {
        *root = target->left;
        free(target);
        return OK;
    }

    /* Case 2 children: check successor before mutating anything */
    SupplierNode *successor = supplier_min(target->right);
    if (!successor) return ERR_STATE;
    if (successor->data.nbDelivery > 0) {
        return ERR_STATE;
    }

    /* Safe to replace target's data with successor's data */
    target->data = successor->data;

    /* Remove the duplicate successor node (its nbDelivery was already verified as 0) */
    return supplier_delete(&target->right, successor->data.id, type);
}

int supplier_update_stats(int id,int deliverynb, double weight){
    SupplierNode *s = supplier_search(root,id);
    if(!s) return ERR_NOT_FOUND;
    (s->data).nbDelivery += deliverynb;
    (s->data).totalQuantity += (deliverynb>0) ? weight : -weight;
    return OK;
}


SupplierNode *supplier_root_get(void)
{
    return root;
}

int supplier_add_entry(const char *name, const char *contact)
{
    if (!name || !*name || !contact || !*contact) {
        return ERR_INVALID;
    }

    Supplier s = {0};
    s.id = next_id++;
    snprintf(s.name, sizeof s.name, "%s", name);
    snprintf(s.contact, sizeof s.contact, "%s", contact);
    s.totalQuantity = 0.0;
    s.nbDelivery = 0;

    SupplierNode *new_root = supplier_insert(root, &s,1);
    if (!new_root) {
        return ERR_MEMORY;
    }

    root = new_root;
    empiler(ADD,(undo_stack_data){ .s = s }, SUPPLIER);
    return s.id;
}

int supplier_update_entry(int id, const char *name, const char *contact, int type)
{
    if (!name || !*name || !contact || !*contact) {
        return ERR_INVALID;
    }

    SupplierNode *node = supplier_search(root, id);
    if (!node) {
        return ERR_NOT_FOUND;
    }
    if(type==1) {
        Supplier sup = node->data;
        empiler(UPDATE, (undo_stack_data){ .s = sup }, SUPPLIER);    
    }
    snprintf(node->data.name, sizeof node->data.name, "%s", name);
    snprintf(node->data.contact, sizeof node->data.contact, "%s", contact);
    return OK;
}

void supplier_free(SupplierNode *root)
{
    if (!root) return;
    supplier_free(root->left);
    supplier_free(root->right);
    free(root);
}
void supplier_decreaseId(void){
    next_id-=1;
}


void supplier_root_set(SupplierNode *new_root){
    root = new_root;
}


int supplier_load_from_file(const char *filepath)
{
    if (!filepath || !*filepath) return ERR_INVALID;

    FILE *fp = fopen(filepath, "r");
    if (!fp) return ERR_NOT_FOUND;

    supplier_free(root);
    root = NULL;

    char line[1024];
    int max_id = 0;

    while (fgets(line, sizeof line, fp)) {
        line[strcspn(line, "\r\n")] = '\0';
        if (line[0] == '\0') continue;

        Supplier s = {0};
        char fmt[128];
        snprintf(fmt, sizeof fmt, "%%d|%%%zu[^|]|%%%zu[^|]|%%lf|%%d",
                 sizeof s.name - 1, sizeof s.contact - 1);

        if (sscanf(line, fmt, &s.id, s.name, s.contact, &s.totalQuantity, &s.nbDelivery) != 5) {
            fclose(fp);
            supplier_free(root);
            root = NULL;
            return ERR_INVALID;
        }

        if (s.id <= 0 || s.name[0] == '\0' || s.contact[0] == '\0') {
            fclose(fp);
            supplier_free(root);
            root = NULL;
            return ERR_INVALID;
        }

        SupplierNode *new_root = supplier_insert(root, &s,2);
        if (!new_root) {
            fclose(fp);
            supplier_free(root);
            root = NULL;
            return ERR_MEMORY;
        }
        root = new_root;

        if (s.id > max_id) max_id = s.id;
    }

    fclose(fp);
    if (max_id >= next_id) next_id = max_id + 1;
    return OK;
}


static int save_node_recursive(FILE *fp, const SupplierNode *node)
{
    if (!node) return OK;

    const Supplier *s = &node->data;
    if (fprintf(fp, "%d|%s|%s|%.6f|%d\n",
                s->id,
                s->name,
                s->contact,
                s->totalQuantity,
                s->nbDelivery) < 0) {
        return ERR_SAVE;
    }

    int r = save_node_recursive(fp, node->left);
    if (r < 0) return r;

    return save_node_recursive(fp, node->right);
}

int supplier_save_to_file(const char *filepath)
{
    if (!filepath || !*filepath) return ERR_INVALID;

    FILE *fp = fopen(filepath, "w");
    if (!fp) return ERR_MEMORY;

    int r = save_node_recursive(fp, root);
    if (r < 0) {
        fclose(fp);
        return r;
    }

    if (fclose(fp) != 0) return ERR_MEMORY;
    return OK;
}