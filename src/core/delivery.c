#include "delivery.h"
#include "waste_type.h"
#include "util.h"
#include <stdio.h>
#include <stdlib.h>

static Delivery *head = NULL, *tail = NULL;
static int next_id = 1;

void delivery_treated(int id){
    Delivery *d;
    d= delivery_find(id);
    d->status=DELIVERY_TREATED;
}

int delivery_add(int type_id, double quantity_kg, const char *date, const char *source)
{
    if (!waste_type_find(type_id)) return ERR_NOT_FOUND;
    if (quantity_kg <= 0.0 || !date || !*date || !util_date_valid(date)) return ERR_INVALID;

    Delivery *d = calloc(1, sizeof *d);
    if (!d) return ERR_MEMORY;
    d->id = next_id++;
    d->type_id = type_id;
    d->quantity_kg = quantity_kg;
    d->status = DELIVERY_RECEIVED;
    snprintf(d->date, sizeof d->date, "%s", date);
    snprintf(d->source, sizeof d->source, "%s", (source && *source) ? source : "-");

    if (tail) tail->next = d; else head = d;
    tail = d;
    printf("done");
    return d->id;
}

Delivery *delivery_find(int id)
{
    for (Delivery *d = head; d; d = d->next)
        if (d->id == id) return d;
    return NULL;
}

Delivery *delivery_first(void) { return head; }

Status delivery_set_status(int id, DeliveryStatus status)
{
    Delivery *d = delivery_find(id);
    if (!d) return ERR_NOT_FOUND;
    d->status = status;
    return OK;
}

int delivery_count_for_type(int type_id)
{
    int n = 0;
    for (Delivery *d = head; d; d = d->next)
        if (d->type_id == type_id) n++;
    return n;
}

double delivery_total_for_type(int type_id)
{
    double sum = 0;
    for (Delivery *d = head; d; d = d->next)
        if (d->type_id == type_id) sum += d->quantity_kg;
    return sum;
}

void delivery_free_all(void)
{
    while (head) {
        Delivery *n = head->next;
        free(head);
        head = n;
    }
    tail = NULL;
    next_id = 1;
}
