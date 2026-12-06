#include "sorting.h"
#include "delivery.h"
#include "util.h"
#include "waste_type.h"
#include "treatment_queue.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


static SortOperation *head = NULL, *tail = NULL;
static int next_id = 1;

int sorting_perform(int delivery_id, double rejected_kg, const char *date)
{
    Delivery *d = delivery_find(delivery_id);
    WasteType *w = waste_type_find(d->type_id);
    if (!d) return ERR_NOT_FOUND;
    if (d->status != DELIVERY_RECEIVED) return ERR_STATE;
    if (rejected_kg < 0.0 || rejected_kg > d->quantity_kg || !date || !*date || !util_date_valid(date)){
        if (!date || !*date || !util_date_valid(date)){
            return ERR_DATE;
        }
        return ERR_INVALID;
    }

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

int sorting_has_delivery(int delivery_id)
{
    for (SortOperation *op = head; op != NULL; op = op->next) {
        if (op->delivery_id == delivery_id) {
            return 1; 
        }
    }
    return 0; 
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


int sorting_save_to_file(const char *filepath)
{
    if (!filepath || !*filepath) return ERR_INVALID;

    FILE *fp = fopen(filepath, "w");
    if (!fp) return ERR_MEMORY;

    for (SortOperation *op = head; op; op = op->next) {
        if (fprintf(fp, "%d|%d|%d|%.6f|%.6f|%s\n",
                    op->id,
                    op->delivery_id,
                    op->type_id,
                    op->sorted_kg,
                    op->rejected_kg,
                    op->date) < 0) {
            fclose(fp);
            return ERR_SAVE;
        }
    }

    if (fclose(fp) != 0) return ERR_MEMORY;
    return OK;
}

int sorting_load_from_file(const char *filepath)
{
    if (!filepath || !*filepath) return ERR_INVALID;

    FILE *fp = fopen(filepath, "r");
    if (!fp) return ERR_NOT_FOUND;

    sorting_free_all();

    char line[1024];
    int max_id = 0;

    while (fgets(line, sizeof line, fp)) {
        line[strcspn(line, "\r\n")] = '\0';
        if (line[0] == '\0') continue;

        int id = 0, delivery_id = 0, type_id = 0;
        double sorted_kg = 0.0, rejected_kg = 0.0;
        char date[DATE_LEN] = {0};

        char fmt[128];
        snprintf(fmt, sizeof fmt, "%%d|%%d|%%d|%%lf|%%lf|%%%zu[^|]",
                 sizeof date - 1);

        if (sscanf(line, fmt,
                   &id, &delivery_id, &type_id,
                   &sorted_kg, &rejected_kg, date) != 6) {
            fclose(fp);
            sorting_free_all();
            return ERR_SAVE;
        }

        if (id <= 0 || sorted_kg < 0.0 || rejected_kg < 0.0 || date[0] == '\0') {
            fclose(fp);
            sorting_free_all();
            return ERR_SAVE;
        }

        SortOperation *op = calloc(1, sizeof *op);
        if (!op) {
            fclose(fp);
            sorting_free_all();
            return ERR_MEMORY;
        }

        op->id = id;
        op->delivery_id = delivery_id;
        op->type_id = type_id;
        op->sorted_kg = sorted_kg;
        op->rejected_kg = rejected_kg;
        snprintf(op->date, sizeof op->date, "%s", date);

        if (tail) tail->next = op;
        else head = op;
        tail = op;

        if (id > max_id) max_id = id;
    }

    fclose(fp);
    next_id = max_id + 1;
    return OK;
}
