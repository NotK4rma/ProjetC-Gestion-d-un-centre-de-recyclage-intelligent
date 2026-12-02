#include "waste_type.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

typedef enum {ADD, DELETE, UPDATE} ActionType;

typedef struct _dataPile{
    ActionType action;
    WasteType waste;
}dataPile;

typedef struct _PileUndo {
    dataPile data;
    struct _PileUndo * next
} PileUndo;



static PileUndo *p;

static WasteType *head = NULL, *tail = NULL;
static int next_id = 1;

static int empiler(ActionType action, WasteType * w);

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
    empiler(ADD, n);
    return n->id;
}

Status waste_type_update(int id, const char *name, const char *category, int recyclable)
{
    WasteType *t = waste_type_find(id);
    empiler(UPDATE, t);
    if (!t) return ERR_NOT_FOUND;
    if (!name || !*name || !category || !*category) return ERR_INVALID;
    if (name_taken(name, id)) return ERR_INVALID;  //compare its id to other record ids, if 2 unique records (different ids) and have the same name the update fails
    snprintf(t->name, sizeof t->name, "%s", name); //same as strncpy
    snprintf(t->category, sizeof t->category, "%s", category);
    t->recyclable = recyclable ? 1 : 0;
    return OK;
}

Status waste_type_remove(int id)
{
    WasteType *t = waste_type_find(id);
    empiler(DELETE, t);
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


static int empiler(ActionType action, WasteType* w){
    PileUndo *n = calloc(1, sizeof(*n));
    if (!n) return ERR_MEMORY;
    n->next=p;
    (n->data).action = action;
    (n->data).waste = *w;
    p=n;

}

static dataPile pop (void){
    PileUndo * aux = p;
    free(p);
    p = p->next;
    return (aux->data);
}

int undo(){
    dataPile d = pop();
    switch (d.action){
        case ADD:
            waste_type_remove(d.waste.id);
            break;

        case UPDATE:
            waste_type_update(d.waste.id,d.waste.name,d.waste.category,d.waste.recyclable);
            break;

        case DELETE:
            WasteType *n = calloc(1, sizeof *n);
            if (!n) return ERR_MEMORY;
            n->id = d.waste.id;
            snprintf(n->name, sizeof n->name, "%s", d.waste.name);
            snprintf(n->category, sizeof n->category, "%s", d.waste.category);
            n->recyclable = d.waste.recyclable ? 1 : 0;
            if (tail) tail->next = n; else head = n;
            tail = n;
            break;
        
        default:
            break;
    }
}