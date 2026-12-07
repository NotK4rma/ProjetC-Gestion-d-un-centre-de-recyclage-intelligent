#ifndef SUPPLIER_H
#define SUPPLIER_H
#include "common.h"

// typedef struct _ListeDel{
//     int idDelivery;
//     struct _ListDel *next;
// } ListDel;

typedef struct{
    int id;
    char name[NAME_LEN];
    char contact[NAME_LEN];
    double totalQuantity;
    int nbDelivery;
    // ListDel * Deliveries;
}Supplier;

typedef struct _SupplierNode{
    Supplier             data;
    struct _SupplierNode *left;
    struct _SupplierNode *right;
} SupplierNode;

SupplierNode *supplier_insert(SupplierNode *root, const Supplier *s, int type);
int           supplier_delete(SupplierNode **root, int id, int type);
SupplierNode *supplier_search(SupplierNode *root, int id);
SupplierNode *supplier_min(SupplierNode *root);
SupplierNode *supplier_max(SupplierNode *root);
void          supplier_free(SupplierNode *root);
SupplierNode *supplier_root_get(void);
int           supplier_add_entry(const char *name, const char *contact);
int           supplier_update_entry(int id, const char *name, const char *contact,int type);
int           supplier_save_to_file(const char *filepath);
int           supplier_load_from_file(const char *filepath);
void          supplier_root_set(SupplierNode *new_root);
int           supplier_update_stats(int id,int nbdeliv, double weight);
void          supplier_decreaseId(void);
int           supplier_count(void);




#endif