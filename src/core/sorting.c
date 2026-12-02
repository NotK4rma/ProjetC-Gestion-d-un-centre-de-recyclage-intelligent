#include "sorting.h"
#include "delivery.h"
#include "util.h"
#include "waste_type.h"
#include "treatment_queue.h"
#include <stdio.h>
#include <stdlib.h>

static SortOperation *head = NULL, *tail = NULL;
static int next_id = 1;

int sorting_perform(int delivery_id, double rejected_kg, const char *date)
{
    Delivery *d = delivery_find(delivery_id);
    WasteType *w = waste_type_find(d->type_id);
    if (!d) return ERR_NOT_FOUND;
    if (d->status != DELIVERY_RECEIVED) return ERR_STATE;
    if (rejected_kg < 0.0 || rejected_kg > d->quantity_kg || !date || !*date || !util_date_valid(date))
        return ERR_INVALID;

    double sorted = d->quantity_kg - rejected_kg;

    SortOperation *op = calloc(1, sizeof *op);
    if (!op) return ERR_MEMORY;

    if (sorted > 0.0) {
        int r = queue_enqueue(d->id, d->type_id, sorted);
        if (r < 0) { free(op); return r; }
    }

    op->id = next_id++;
    op->delivery_id = d->id;
    op->type_id = d->type_id;
    op->sorted_kg = w->recyclable ? sorted : 0.0;     // Check i4a recyclable put sorted otherwise none is sorted (=0)
    op->rejected_kg = w->recyclable ? rejected_kg : d->quantity_kg; //if not recyclable all the weight is rejected.
    snprintf(op->date, sizeof op->date, "%s", date);

    if (tail) tail->next = op; else head = op;
    tail = op;

    delivery_set_status(d->id, DELIVERY_SORTED);
    return op->id;
}

SortOperation *sorting_first(void) { return head; }

double sorting_sorted_for_type(int type_id)
{
    double sum = 0;
    for (SortOperation *o = head; o; o = o->next)
        if (o->type_id == type_id) sum += o->sorted_kg;
    return sum;
}

double sorting_rejected_for_type(int type_id)
{
    double sum = 0;
    for (SortOperation *o = head; o; o = o->next)
        if (o->type_id == type_id) sum += o->rejected_kg;
    return sum;
}

void sorting_free_all(void)
{
    while (head) {
        SortOperation *n = head->next;
        free(head);
        head = n;
    }
    tail = NULL;
    next_id = 1;
}
