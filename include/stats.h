#ifndef STATS_H
#define STATS_H
#include "common.h"

typedef struct {
    int    type_id;
    char   name[NAME_LEN];
    double received, sorted, rejected, treated, pending;
} TypeStats;

typedef struct {
    double received, sorted, rejected, treated, pending;
    double recycling_rate;      /* traite / recu, en % */
    int    nb_types;
    TypeStats *per_type;        /* tableau de nb_types elements */
} Stats;

Status stats_compute(Stats *out);
void   stats_free(Stats *s);

#endif
