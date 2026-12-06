#ifndef UNDO_STACK
#define UNDO_STACK
#include "waste_type.h"
#include "supplier.h"

typedef union undo_stack{
    WasteType w;
    Supplier s;
}undo_stack_data;

typedef enum {ADD, DELETE, UPDATE} ActionType;
typedef enum {SUPPLIER, WASTE} ActionClass;


typedef struct _dataPile{
    ActionType action;
    ActionClass clas;
    undo_stack_data item;
}dataPile;

typedef struct _PileUndo {
    dataPile data;
    struct _PileUndo * next;
} PileUndo;



int empiler(ActionType action,undo_stack_data data, ActionClass class);
int PileVide(void);
int waste_type_undo(void);
int supplier_undo(void);
ActionClass sommetClass(void);




#endif
