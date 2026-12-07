#include "stats.h"
#include "waste_type.h"
#include "delivery.h"
#include "sorting.h"
#include "supplier.h"
#include "treatment_queue.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

Status stats_compute(Stats *out)
{
    memset(out, 0, sizeof *out);
    int *t = delivery_count_per_status();
    out->nbApport = t[0];
    out->nbTrie = t[1];
    out->nbTraite = t[2];
    out->nbTotale = t[3];
    int n = waste_type_count();
    if (n == 0) return OK;

    out->per_type = calloc((size_t)n, sizeof(TypeStats));
    if (!out->per_type) return ERR_MEMORY;
    out->nb_types = n;
    out->nb_fourn = supplier_count();

    int i = 0;
    for (WasteType *t = waste_type_first(); t; t = t->next, i++) {
        TypeStats *s = &out->per_type[i];
        s->type_id = t->id;
        snprintf(s->name, sizeof s->name, "%s", t->name);
        s->received = delivery_total_for_type(t->id);
        s->sorted   = sorting_sorted_for_type(t->id);
        s->rejected = sorting_rejected_for_type(t->id);
        s->treated  = queue_treated_for_type(t->id);
        s->pending  = queue_pending_for_type(t->id);

        out->received += s->received;
        out->sorted   += s->sorted;
        out->rejected += s->rejected;
        out->treated  += s->treated;
        out->pending  += s->pending;
    }
    out->recycling_rate = out->received > 0 ? out->treated / out->received * 100.0 : 0.0;

    return OK;
}

void stats_free(Stats *s)
{
    free(s->per_type);
    s->per_type = NULL;
    s->nb_types = 0;
}
