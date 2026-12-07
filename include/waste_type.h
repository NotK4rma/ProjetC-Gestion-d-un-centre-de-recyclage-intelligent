#ifndef WASTE_TYPE_H
#define WASTE_TYPE_H
#include "common.h"

typedef struct WasteType {
    int  id;
    char name[NAME_LEN];
    char category[NAME_LEN];
    int  recyclable;              // 1 = recyclable, 0 = non recyclable 
    struct WasteType *next;
} WasteType;

int        waste_type_add(const char *name, const char *category, int recyclable);
Status     waste_type_update(int id, const char *name, const char *category, int recyclable, int type);
Status     waste_type_remove(int id, int type);
WasteType *waste_type_find(int id);
WasteType *waste_type_first(void);
int        waste_type_count(void);
void       waste_type_free_all(void);
// int        waste_type_undo(void);
// int        PileVide(void);
void       update_list(WasteType *n);
int        waste_type_load_from_file(const char *filepath);
int        waste_type_save_to_file(const char *filepath);
void       waste_decreaseId(void);



#endif
