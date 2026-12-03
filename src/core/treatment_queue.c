#include "treatment_queue.h"
#include "delivery.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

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

int save_batches(const char *filepath)
{
    if (!filepath || !*filepath) return ERR_INVALID;

    FILE *fp = fopen(filepath, "w");
    if (!fp) return ERR_MEMORY;

    for (Batch *b = front; b; b = b->next) {
        if (fprintf(fp, "%d|%d|%d|%.6f\n",
                    b->id,
                    b->delivery_id,
                    b->type_id,
                    b->quantity_kg) < 0) {
            fclose(fp);
            return ERR_SAVE;
        }
    }

    if (fclose(fp) != 0) return ERR_MEMORY;
    return OK;
}

int load_batches(const char *filepath)
{
    if (!filepath || !*filepath) return ERR_INVALID;

    FILE *fp = fopen(filepath, "r");
    if (!fp) return ERR_NOT_FOUND;

    /* Clear only the pending batch queue */
    while (front) {
        Batch *n = front->next;
        free(front);
        front = n;
    }
    rear = NULL;
    size = 0;

    char line[512];
    int max_id = 0;

    while (fgets(line, sizeof line, fp)) {
        line[strcspn(line, "\r\n")] = '\0';
        if (line[0] == '\0') continue;

        int id = 0, delivery_id = 0, type_id = 0;
        double qty = 0.0;

        if (sscanf(line, "%d|%d|%d|%lf", &id, &delivery_id, &type_id, &qty) != 4) {
            fclose(fp);
            while (front) { Batch *n = front->next; free(front); front = n; }
            rear = NULL;
            size = 0;
            return ERR_SAVE;
        }

        if (id <= 0 || qty <= 0.0) {
            fclose(fp);
            while (front) { Batch *n = front->next; free(front); front = n; }
            rear = NULL;
            size = 0;
            return ERR_SAVE;
        }

        Batch *b = calloc(1, sizeof *b);
        if (!b) {
            fclose(fp);
            while (front) { Batch *n = front->next; free(front); front = n; }
            rear = NULL;
            size = 0;
            return ERR_MEMORY;
        }

        b->id = id;
        b->delivery_id = delivery_id;
        b->type_id = type_id;
        b->quantity_kg = qty;

        if (rear) rear->next = b;
        else front = b;
        rear = b;
        size++;

        if (id > max_id) max_id = id;
    }

    fclose(fp);
    if (max_id >= next_id) next_id = max_id + 1;
    return OK;
}



int save_treated(const char *filepath)
{
    if (!filepath || !*filepath) return ERR_INVALID;

    FILE *fp = fopen(filepath, "w");
    if (!fp) return ERR_MEMORY;

    for (Treated *t = treated_head; t; t = t->next) {
        if (fprintf(fp, "%d|%d|%.6f\n",
                    t->batch_id,
                    t->type_id,
                    t->quantity_kg) < 0) {
            fclose(fp);
            return ERR_SAVE;
        }
    }

    if (fclose(fp) != 0) return ERR_MEMORY;
    return OK;
}

int load_treated(const char *filepath)
{
    if (!filepath || !*filepath) return ERR_INVALID;

    FILE *fp = fopen(filepath, "r");
    if (!fp) return ERR_NOT_FOUND;

    while (treated_head) {
        Treated *n = treated_head->next;
        free(treated_head);
        treated_head = n;
    }

    Treated *new_head = NULL, *new_tail = NULL;
    char line[512];
    int max_batch_id = 0;

    while (fgets(line, sizeof line, fp)) {
        line[strcspn(line, "\r\n")] = '\0';
        if (line[0] == '\0') continue;

        int batch_id = 0, type_id = 0;
        double qty = 0.0;

        if (sscanf(line, "%d|%d|%lf", &batch_id, &type_id, &qty) != 3) {
            fclose(fp);
            while (new_head) { Treated *n = new_head->next; free(new_head); new_head = n; }
            return ERR_SAVE;
        }

        if (batch_id <= 0 || qty <= 0.0) {
            fclose(fp);
            while (new_head) { Treated *n = new_head->next; free(new_head); new_head = n; }
            return ERR_SAVE;
        }

        Treated *t = calloc(1, sizeof *t);
        if (!t) {
            fclose(fp);
            while (new_head) { Treated *n = new_head->next; free(new_head); new_head = n; }
            return ERR_MEMORY;
        }

        t->batch_id = batch_id;
        t->type_id = type_id;
        t->quantity_kg = qty;

        /* Preserve file order when loading */
        if (new_tail) new_tail->next = t;
        else new_head = t;
        new_tail = t;

        if (batch_id > max_batch_id) max_batch_id = batch_id;
    }

    fclose(fp);
    treated_head = new_head;
    if (max_batch_id >= next_id) next_id = max_batch_id + 1;
    return OK;
}
