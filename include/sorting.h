#ifndef SORTING_H
#define SORTING_H
#include "common.h"

typedef struct SortOperation {
    int    id;
    int    delivery_id;
    int    type_id;
    double sorted_kg;       /* quantite valide, envoyee en file de traitement */
    double rejected_kg;     /* refus de tri                                  */
    char   date[DATE_LEN];
    struct SortOperation *next;
} SortOperation;

int            sorting_perform(int delivery_id, double rejected_kg, const char *date);
SortOperation *sorting_first(void);
double         sorting_sorted_for_type(int type_id);
double         sorting_rejected_for_type(int type_id);
void           sorting_free_all(void);
int            sorting_load_from_file(const char *filepath);
int            sorting_save_to_file(const char *filepath);
int            sorting_has_delivery(int delivery_id);


#endif
