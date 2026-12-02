#include "treatment_queue.h"
#include "delivery.h"
#include <stdlib.h>

static Batch *front = NULL, *rear = NULL;
static Treated *treated_head = NULL;
static int size = 0;
static int next_id = 1;

int queue_enqueue(int delivery_id, int type_id, double quantity_kg) //emfiler
{
    if (quantity_kg <= 0.0) return ERR_INVALID;
    Batch *b = calloc(1, sizeof *b);
    if (!b) return ERR_MEMORY;
    b->id = next_id++;
    b->delivery_id = delivery_id;
    b->type_id = type_id;
    b->quantity_kg = quantity_kg;

    if (rear) rear->next = b; else front = b;
    rear = b;
    size++;
    return b->id;
}

int queue_treat_next(void) //defiler 
{
    if (!front) return ERR_NOT_FOUND;

    Treated *t = calloc(1, sizeof *t);
    if (!t) return ERR_MEMORY;

    Batch *b = front;
    front = b->next;
    if (!front) rear = NULL;
    size--;

    t->batch_id = b->id;
    t->type_id = b->type_id;
    t->quantity_kg = b->quantity_kg;
    t->next = treated_head;
    treated_head = t;
    delivery_treated(b->id);

    int id = b->id;
    free(b);
    return id;
}

Batch *queue_front(void) { return front; }
int    queue_size(void)  { return size; }

double queue_pending_for_type(int type_id)
{
    double sum = 0;
    for (Batch *b = front; b; b = b->next)
        if (b->type_id == type_id) sum += b->quantity_kg;
    return sum;
}

double queue_treated_for_type(int type_id)
{
    double sum = 0;
    for (Treated *t = treated_head; t; t = t->next)
        if (t->type_id == type_id) sum += t->quantity_kg;
    return sum;
}

void queue_free_all(void)
{
    while (front) { Batch *n = front->next; free(front); front = n; }
    rear = NULL;
    while (treated_head) { Treated *n = treated_head->next; free(treated_head); treated_head = n; }
    size = 0;
    next_id = 1;
}
