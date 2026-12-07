#include "waste_type.h"
#include "delivery.h"
#include "undo_stack.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

// typedef enum {ADD, DELETE, UPDATE} ActionType;

// typedef struct _dataPile{
//     ActionType action;
//     WasteType waste;
// }dataPile;

// typedef struct _PileUndo {
//     dataPile data;
//     struct _PileUndo * next;
// } PileUndo;



// static PileUndo *p = NULL;

static WasteType *head = NULL, *tail = NULL;
static int next_id = 1;

// static int empiler(ActionType action, WasteType * w);

static int name_taken(const char *name, int ignore_id)
{
    for (WasteType *t = head; t; t = t->next)
        if (t->id != ignore_id && strcasecmp(t->name, name) == 0) 
            return 1;
    return 0;
}

int waste_type_add(const char *name, const char *category, int recyclable)
{
    if (!name || !*name || !category || !*category) return ERR_INVALID;
    if (name_taken(name, 0)) return ERR_INVALID;  //compare to a unique non existent id (=0) so if the name exists we can be sure its a different record and not the same record being compared to itself.

    WasteType *n = calloc(1, sizeof *n);
    if (!n) return ERR_MEMORY;
    n->id = next_id++;
    snprintf(n->name, sizeof n->name, "%s", name);
    snprintf(n->category, sizeof n->category, "%s", category);
    n->recyclable = recyclable ? 1 : 0;

    if (tail) tail->next = n; else head = n;
    tail = n;
    empiler(ADD, (undo_stack_data){ .w = *n }, WASTE);
    return n->id;
}

void waste_decreaseId(void){
    next_id-=1;
}

Status waste_type_update(int id, const char *name, const char *category, int recyclable, int type)
{
    WasteType *t = waste_type_find(id);
    if (!t) return ERR_NOT_FOUND;
    if (type==1) empiler(UPDATE, (undo_stack_data){ .w = *t }, WASTE);
    if (!name || !*name || !category || !*category) return ERR_INVALID;
    if (name_taken(name, id)) return ERR_INVALID;  //compare its id to other record ids, if 2 unique records (different ids) and have the same name the update fails
    snprintf(t->name, sizeof t->name, "%s", name); //same as strncpy
    snprintf(t->category, sizeof t->category, "%s", category);
    t->recyclable = recyclable ? 1 : 0;
    return OK;
}

Status waste_type_remove(int id, int type) //type 1 = remove 3adi , type 2 undo mel pile dont stack. Could use enum to be more readable
{
    if (delivery_count_for_type(id) > 0) return ERR_STATE;
    WasteType *t = waste_type_find(id);
    if (type==1) empiler(DELETE, (undo_stack_data){ .w = *t }, WASTE);
    WasteType *prev = NULL;
    for (WasteType *t = head; t; prev = t, t = t->next) {
        if (t->id == id) {
            if (prev) prev->next = t->next; else head = t->next;
            if (t == tail) tail = prev;
            free(t);
            return OK;
        }
    }
    return ERR_NOT_FOUND;
}

WasteType *waste_type_find(int id)
{
    for (WasteType *t = head; t; t = t->next)
        if (t->id == id) return t;
    return NULL;
}

WasteType *waste_type_first(void) { return head; }

int waste_type_count(void)
{
    int n = 0;
    for (WasteType *t = head; t; t = t->next) n++;
    return n;
}

void waste_type_free_all(void)
{
    while (head) {
        WasteType *n = head->next;
        free(head);
        head = n;
    }
    tail = NULL;
    next_id = 1;
}


// static int empiler(ActionType action, WasteType* w){
//     PileUndo *n = calloc(1, sizeof(*n));
//     if (!n) return ERR_MEMORY;
//     n->next=p;
//     (n->data).action = action;
//     (n->data).waste = *w;
//     p=n;
//     return OK;

// }

// static dataPile pop (void){
//     PileUndo * aux = p;
//     free(p);
//     p = p->next;
//     return (aux->data);
// }

// int PileVide(void){
//     return p==NULL;
// }

void update_list(WasteType *n){
    if (tail) tail->next = n; else head = n;
    tail = n;
}

// int waste_type_undo(void){
//     dataPile d = pop();
//     switch (d.action){
//         case ADD:
//             waste_type_remove(d.waste.id,2);
//             return OK;
//             break;

//         case UPDATE:
//             waste_type_update(d.waste.id,d.waste.name,d.waste.category,d.waste.recyclable,2);
//             return OK;
//             break;

//         case DELETE:
//             WasteType *n = calloc(1, sizeof *n);
//             if (!n) return ERR_MEMORY;
//             n->id = d.waste.id;
//             snprintf(n->name, sizeof n->name, "%s", d.waste.name);
//             snprintf(n->category, sizeof n->category, "%s", d.waste.category);
//             n->recyclable = d.waste.recyclable ? 1 : 0;
//             if (tail) tail->next = n; else head = n;
//             tail = n;
//             return OK;
//             break;
        
//         default:
//             return ERR_STATE;
//             break;
//     }

    
// }


int waste_type_save_to_file(const char *filepath)
{
    if (!filepath || !*filepath) return ERR_INVALID;

    FILE *fp = fopen(filepath, "w");
    if (!fp) return ERR_MEMORY; 

    for (WasteType *curr = head; curr; curr = curr->next) {
        if (fprintf(fp, "%d|%s|%s|%d\n",
                    curr->id,
                    curr->name,
                    curr->category,
                    curr->recyclable ? 1 : 0) < 0) {
            fclose(fp);
            return ERR_SAVE;
        }
    }

    if (fclose(fp) != 0) return ERR_MEMORY;
    return OK;
}

int waste_type_load_from_file(const char *filepath)
{
    if (!filepath || !*filepath) return ERR_INVALID;

    FILE *fp = fopen(filepath, "r");
    if (!fp) return ERR_NOT_FOUND;

    waste_type_free_all();

    char line[1024];
    int max_id = 0;

    while (fgets(line, sizeof line, fp)) {
        line[strcspn(line, "\r\n")] = '\0';
        if (line[0] == '\0') continue; 

        int id = 0;  //initialize all the variables to 0 in case of an error
        int recyclable = 0;
        char name[sizeof(((WasteType *)0)->name)] = {0}; //sets all bytes to \0
        char category[sizeof(((WasteType *)0)->category)] = {0};

        /* %[^|] reads up to '|' without overflowing the destination buffer */
        char fmt[128];
        snprintf(fmt, sizeof fmt, "%%d|%%%zu[^|]|%%%zu[^|]|%%d",    //%zu format specifier for unsigned int (return type of sizeof())
                                                                    // ^ is negation, so anything other than |, the regex matches and int | reads up to 63 charachters different than | does the same thing again | reads another int (id,name,cat,recyclable) 
                 sizeof name - 1, sizeof category - 1);

        if ((sscanf(line, fmt, &id, name, category, &recyclable) != 4) || (id <= 0 || name[0] == '\0' || category[0] == '\0')) {   //sscanf reads from string instead of sntdin or file, matches the line with the fmt regex, returns the number of fields read, if diffeernt from 4 it means string was malformated and writes the data into the variables set in the 
            fclose(fp);
            waste_type_free_all();
            return ERR_SAVE;
        }


        WasteType *n = calloc(1, sizeof *n);
        if (!n) {
            fclose(fp);
            waste_type_free_all();
            return ERR_MEMORY;
        }

        n->id = id;
        snprintf(n->name, sizeof n->name, "%s", name);
        snprintf(n->category, sizeof n->category, "%s", category);
        n->recyclable = recyclable ? 1 : 0;

        if (tail) tail->next = n;
        else head = n;
        tail = n;

        if (id > max_id) max_id = id;
    }

    fclose(fp);
    next_id = max_id + 1;
    return OK;
}