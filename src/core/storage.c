#include "storage.h"
#include "waste_type.h"
#include "treatment_queue.h"
#include "delivery.h"
#include "sorting.h"
#include "supplier.h"

#define PATH_WASTE "files/waste.txt"
#define PATH_DELIVERY "files/delivery.txt"
#define PATH_SORTED "files/sorted.txt"
#define PATH_TREATED "files/treated.txt"
#define PATH_QUEUE "files/queuebatch.txt"
#define PATH_SUPPLIER "files/supplier.txt"

int storage_save_all(void)
{
    int r;

    r = waste_type_save_to_file(PATH_WASTE);
    if (r < 0) return r;

    r = delivery_save_to_file(PATH_DELIVERY);
    if (r < 0) return r;

    r = sorting_save_to_file(PATH_SORTED);
    if (r < 0) return r;

    r = save_batches(PATH_QUEUE);
    if (r < 0) return r;

    r = save_treated(PATH_TREATED);
    if (r < 0) return r;

    r = supplier_save_to_file(PATH_SUPPLIER);
    if (r < 0) return r;

    return OK;
}

int storage_load_all(void)
{
    int r;

    r = waste_type_load_from_file(PATH_WASTE);
    if (r < 0 && r != ERR_NOT_FOUND) return r;

    r = delivery_load_from_file(PATH_DELIVERY);
    if (r < 0 && r != ERR_NOT_FOUND) return r;

    r = sorting_load_from_file(PATH_SORTED);
    if (r < 0 && r != ERR_NOT_FOUND) return r;

    r = load_batches(PATH_QUEUE);
    if (r < 0 && r != ERR_NOT_FOUND) return r;

    r = load_treated(PATH_TREATED);
    if (r < 0 && r != ERR_NOT_FOUND) return r;

    r = supplier_load_from_file(PATH_SUPPLIER);
    if (r < 0 && r != ERR_NOT_FOUND) return r;

    return OK;
}