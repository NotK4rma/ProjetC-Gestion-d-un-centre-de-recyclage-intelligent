#ifndef DELIVERY_H
#define DELIVERY_H
#include "common.h"

typedef enum { DELIVERY_RECEIVED, DELIVERY_SORTED, DELIVERY_TREATED} DeliveryStatus;

typedef struct Delivery {
    int    id;
    int    type_id;
    double quantity_kg;
    char   date[DATE_LEN];
    char   source[NAME_LEN];
    DeliveryStatus status;
    struct Delivery *next;
} Delivery;

int       delivery_add(int type_id, double quantity_kg, const char *date, const char *source);
Delivery *delivery_find(int id);
Delivery *delivery_first(void);
Status    delivery_set_status(int id, DeliveryStatus status);
int       delivery_count_for_type(int type_id);
double    delivery_total_for_type(int type_id);
void      delivery_free_all(void);
void      delivery_treated(int id);
int       delivery_load_from_file(const char *filepath);
int       delivery_save_to_file(const char *filepath);
int       delivery_remove(int id);
int      *delivery_count_per_status(void);


#endif
