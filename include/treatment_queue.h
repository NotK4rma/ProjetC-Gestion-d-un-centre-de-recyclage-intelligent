#ifndef TREATMENT_QUEUE_H
#define TREATMENT_QUEUE_H
#include "common.h"

/* Lot en attente de traitement (element de la file FIFO). */
typedef struct Batch {
    int    id;
    int    delivery_id;
    int    type_id;
    double quantity_kg;
    struct Batch *next;
} Batch;

/* Lot deja traite (historique, utilise par les statistiques). */
typedef struct Treated {
    int    batch_id;
    int    type_id;
    double quantity_kg;
    struct Treated *next;
} Treated;

int    queue_enqueue(int delivery_id, int type_id, double quantity_kg);
int    queue_treat_next(void);              /* defile + historise, renvoie l'id du lot */
Batch *queue_front(void);
int    queue_size(void);
double queue_pending_for_type(int type_id);
double queue_treated_for_type(int type_id);
void   queue_free_all(void);
int    load_treated(const char *filepath);
int    save_treated(const char *filepath);
int    load_batches(const char *filepath);
int    save_batches(const char *filepath);


#endif
