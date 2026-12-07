#include <stdlib.h>
#include <stdio.h>
#include "common.h"
#include "undo_stack.h"
#include "waste_type.h"
#include "supplier.h"

static PileUndo *p = NULL;

int empiler(ActionType action, undo_stack_data data, ActionClass clas){
    PileUndo *n = calloc(1, sizeof(*n));
    if (!n) return ERR_MEMORY;
    n->next=p;
    (n->data).action = action;
    (n->data).clas = clas;
    (n->data).item = data;
    p=n;
    return OK;

}

static dataPile pop (void){
    if(p){
    PileUndo * aux = p;
    free(p);
    p = aux->next;
    return (aux->data);}
    return (dataPile){0};
}

ActionClass sommetClass(void){
    return p->data.clas;
}

int PileVide(void){
    return p==NULL;
}


int waste_type_undo(void)
{
    dataPile d = pop();

    switch (d.action) {
        case ADD:
            waste_type_remove(d.item.w.id, 2);
            waste_decreaseId();
            return OK;

        case UPDATE:
            waste_type_update(
                d.item.w.id,
                d.item.w.name,
                d.item.w.category,
                d.item.w.recyclable,
                2
            );
            return OK;

        case DELETE: {
            WasteType *n = calloc(1, sizeof *n);
            if (!n) return ERR_MEMORY;
            n->id = d.item.w.id;
            snprintf(n->name, sizeof n->name, "%s", d.item.w.name);
            snprintf(n->category, sizeof n->category, "%s", d.item.w.category);
            n->recyclable = d.item.w.recyclable ? 1 : 0;
            n->next = NULL;
            update_list(n);
            return OK;
        }

        default:
            return ERR_STATE;
    }
}

int supplier_undo(void)
{
    dataPile d = pop();
    SupplierNode *root = supplier_root_get();
    Supplier s = d.item.s;

    switch (d.action) {
        case ADD: 
            int status = supplier_delete(&root, s.id, 2);
            if (status != OK) return status;
            supplier_root_set(root);
            supplier_decreaseId();
            return OK;
            break;

        case UPDATE: 
            SupplierNode *node = supplier_search(root, s.id);
            if (!node) return ERR_NOT_FOUND;

            snprintf(node->data.name, sizeof node->data.name, "%s", s.name);
            snprintf(node->data.contact, sizeof node->data.contact, "%s", s.contact);
            node->data.totalQuantity = s.totalQuantity;
            node->data.nbDelivery = s.nbDelivery;
            return OK;
            break;

        case DELETE: 
            SupplierNode *new_root = supplier_insert(root, &s, 2);
            if (!new_root) return ERR_MEMORY;

            supplier_root_set(new_root);
            return OK;
            break;

        default:
            return ERR_STATE;
    }
}