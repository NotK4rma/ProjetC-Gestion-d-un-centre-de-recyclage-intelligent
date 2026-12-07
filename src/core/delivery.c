#include "delivery.h"
#include "waste_type.h"
#include "supplier.h"
#include "sorting.h"
#include "util.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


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
    if (quantity_kg <= 0.0 || !date || !*date || !util_date_valid(date)) {
        if(!date || !*date || !util_date_valid(date)) return ERR_DATE;
        return ERR_INVALID;
    }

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

int delivery_remove(int id)
{   
    if(sorting_has_delivery(id)){
        return ERR_STATE;
    }else{
        Delivery *prev = NULL;
        for (Delivery *curr = head; curr; prev = curr, curr = curr->next) {
            if (curr->id == id) {
                if (prev) {
                    prev->next = curr->next;
                } else {
                    head = curr->next;
                }

                if (curr == tail) {
                    tail = prev;
                }

                free(curr);
                return OK;
            }
        }
    }
    return ERR_NOT_FOUND;
}

Delivery *delivery_find(int id)
{
    for (Delivery *d = head; d; d = d->next)
        if (d->id == id) return d;
    return NULL;
}

int * delivery_count_per_status(void){
    int *t = calloc(4, sizeof(int));
    for(Delivery *d = head; d; d = d->next){
        if(d->status == DELIVERY_TREATED)*(t+2)+=1;
        else if(d->status == DELIVERY_SORTED)*(t+1)+=1;
        else if(d->status == DELIVERY_RECEIVED)*(t+0)+=1;
        *(t+3)+=1;
    }
    return t;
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


int delivery_save_to_file(const char *filepath)
{
    if (!filepath || !*filepath) return ERR_INVALID;

    FILE *fp = fopen(filepath, "w");
    if (!fp) return ERR_MEMORY;

    for (Delivery *d = head; d; d = d->next) {
        if (fprintf(fp, "%d|%d|%.6f|%s|%s|%d\n",
                    d->id,
                    d->type_id,
                    d->quantity_kg,
                    d->date,
                    d->source,
                    (int)d->status) < 0) {
            fclose(fp);
            return ERR_SAVE;
        }
    }

    if (fclose(fp) != 0) return ERR_MEMORY;
    return OK;
}

int delivery_load_from_file(const char *filepath)
{
    if (!filepath || !*filepath) return ERR_INVALID;

    FILE *fp = fopen(filepath, "r");
    if (!fp) return ERR_NOT_FOUND;

    delivery_free_all();

    char line[1024];
    int max_id = 0;

    while (fgets(line, sizeof line, fp)) {
        line[strcspn(line, "\r\n")] = '\0';
        if (line[0] == '\0') continue;

        int id = 0, type_id = 0, status_val = 0;
        double qty = 0.0;
        char date[DATE_LEN] = {0};
        char source[NAME_LEN] = {0};

        char fmt[128];
        snprintf(fmt, sizeof fmt, "%%d|%%d|%%lf|%%%zu[^|]|%%%zu[^|]|%%d",
                 sizeof date - 1, sizeof source - 1);

        if (sscanf(line, fmt, &id, &type_id, &qty, date, source, &status_val) != 6) {
            fclose(fp);
            delivery_free_all();
            return ERR_SAVE;
        }

        if (id <= 0 || qty <= 0.0 || date[0] == '\0' || source[0] == '\0') {
            fclose(fp);
            delivery_free_all();
            return ERR_SAVE;
        }

        Delivery *d = calloc(1, sizeof *d);
        if (!d) {
            fclose(fp);
            delivery_free_all();
            return ERR_MEMORY;
        }

        d->id = id;
        d->type_id = type_id;
        d->quantity_kg = qty;
        snprintf(d->date, sizeof d->date, "%s", date);
        snprintf(d->source, sizeof d->source, "%s", source);
        d->status = (DeliveryStatus)status_val;

        if (tail) tail->next = d;
        else head = d;
        tail = d;

        if (id > max_id) max_id = id;
    }

    fclose(fp);
    next_id = max_id + 1;
    return OK;
}