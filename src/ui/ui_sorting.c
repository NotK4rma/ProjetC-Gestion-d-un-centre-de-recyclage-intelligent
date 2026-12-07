#include "ui.h"
#include "ui_common.h"
#include "waste_type.h"
#include "delivery.h"
#include "sorting.h"
#include "util.h"
#include <stdio.h>
#define NbMachine 3 //nbre of available machines to sort the waste
#define ms_per_kg_per_tick 0.5 // time taken(in ms) per tick of the timer to treat 1kg of waste formula is ms_per_kg_per_time * weight

static GtkListStore *store_pending, *store_history;
static GtkWidget *tree_pending, *tree_history, *entry_rejected, *entry_date, *nbMachineDispo;


typedef struct{
    guint  slot_timer_id;
    int    slot_delivery_id;
    double slot_rejected_kg;
    char   slot_date[DATE_LEN];
    int    slot_progress;
} machine; 

static machine slot[NbMachine] = {0};

static int available_machines(void){
    int t=NbMachine;
    for(int m=0; m<NbMachine; m++){
        if(slot[m].slot_timer_id != 0) t-=1; 
    }
    return t;
}

static const char *type_name(int id)
{
    WasteType *t = waste_type_find(id);
    return t ? t->name : "?";
}

static gboolean on_sort_tick(gpointer user_data)
{
    int slotn = GPOINTER_TO_INT(user_data);
    slot[slotn].slot_progress += 10;
    if (slot[slotn].slot_progress > 100) slot[slotn].slot_progress = 100;

    GtkTreeModel *model = GTK_TREE_MODEL(store_pending);
    GtkTreeIter it;
    for (gboolean ok = gtk_tree_model_get_iter_first(model, &it); ok; ok = gtk_tree_model_iter_next(model, &it)) {
        gchar *id_str = NULL;
        gtk_tree_model_get(model, &it, 0, &id_str, -1);
        int row_id = id_str ? atoi(id_str) : -1;
        g_free(id_str);
        if (row_id == slot[slotn].slot_delivery_id) {
            gtk_list_store_set(store_pending, &it, 5, slot[slotn].slot_progress, -1);
            break;
        }
    }

    if (slot[slotn].slot_progress < 100) {
        return G_SOURCE_CONTINUE;
    }

    int r = sorting_perform(slot[slotn].slot_delivery_id, slot[slotn].slot_rejected_kg, slot[slotn].slot_date);
    if (r < 0) {
        ui_error_status(r);
    }

    slot[slotn].slot_timer_id = 0;
    slot[slotn].slot_delivery_id = -1;
    slot[slotn].slot_progress = 0;
    ui_sorting_refresh();
    return G_SOURCE_REMOVE;
}

static gboolean stop_sort_timer(int delivery_id)
{
    if (!delivery_find(delivery_id)) {
        return FALSE;
    }

    for (int m = 0; m < NbMachine; m++) {
        if (slot[m].slot_timer_id != 0 && slot[m].slot_delivery_id == delivery_id) {
            g_source_remove(slot[m].slot_timer_id);
            slot[m].slot_timer_id = 0;
            slot[m].slot_delivery_id = -1;
            slot[m].slot_progress = 0;
            return TRUE;
        }
    }

    return FALSE;
}

void ui_sorting_refresh(void)  // refreshes both tables views by clearing both stores then appending them to the tree/table view
{
    gtk_list_store_clear(store_pending);   
    for (Delivery *d = delivery_first(); d; d = d->next) {
        if (d->status != DELIVERY_RECEIVED) continue;
        char id[16], qty[32];
        snprintf(id, sizeof id, "%d", d->id);
        snprintf(qty, sizeof qty, "%.2f", d->quantity_kg);
        GtkTreeIter it; //tree iterator (points to the last row of the table)
        gtk_list_store_append(store_pending, &it); //adds a new row to the table which "it" points to  
        int prog = 0;
        for (int m = 0; m < NbMachine; m++) {
            if (slot[m].slot_timer_id != 0 && slot[m].slot_delivery_id == d->id) {
                prog = slot[m].slot_progress;
                break;
            }
        }
        gtk_list_store_set(store_pending, &it, 0, id, 1, type_name(d->type_id),2, qty, 3, d->date, 4, d->source, 5, prog, -1);//sets the values for said row
                             //-1 acts as the terminator to indicate end of the couple (column,value)
    }

    char txt[100];
    snprintf(txt, sizeof txt, "Le nombre de machine disponibles est : %d", available_machines());
    gtk_label_set_text(GTK_LABEL(nbMachineDispo), txt);

    gtk_list_store_clear(store_history);
    for (SortOperation *o = sorting_first(); o; o = o->next) {
        char id[16], dl[16], s[32], r[32];
        snprintf(id, sizeof id, "%d", o->id);
        snprintf(dl, sizeof dl, "%d", o->delivery_id);
        snprintf(s, sizeof s, "%.2f", o->sorted_kg);
        snprintf(r, sizeof r, "%.2f", o->rejected_kg);
        GtkTreeIter it;
        gtk_list_store_append(store_history, &it);
        gtk_list_store_set(store_history, &it, 0, id, 1, dl, 2, type_name(o->type_id),
                           3, s, 4, r, 5, o->date, -1);
    }
}

static void on_sort(GtkButton *b, gpointer data)
{
    (void)b; (void)data;
    int id = ui_tree_selected_id(tree_pending); //returns value of the id column of the row
    if (id < 0) { ui_message(GTK_MESSAGE_WARNING, "Selectionnez un apport a trier."); return; }

    double rejected = 0;
    const char *txt = gtk_entry_get_text(GTK_ENTRY(entry_rejected));
    if (*txt && !util_parse_double(txt, &rejected)) {
        ui_message(GTK_MESSAGE_WARNING, "Quantite refusee invalide.");
        return;
    }

    const char *date_txt = gtk_entry_get_text(GTK_ENTRY(entry_date));
    if (!date_txt || !*date_txt || !util_date_valid(date_txt)) {
        ui_error_status(ERR_DATE);
        return;
    }

    for (int m = 0; m < NbMachine; m++) {
        if (slot[m].slot_timer_id != 0 && slot[m].slot_delivery_id == id) {
            ui_message(GTK_MESSAGE_WARNING, "Cet apport est deja en cours de tri.");
            return;
        }
    }

    int slotn = -1;
    for (int m = 0; m < NbMachine; m++) {
        if (slot[m].slot_timer_id == 0) {
            slotn = m;
            break;
        }
    }
    if (slotn < 0) {
        ui_message(GTK_MESSAGE_WARNING, "Toutes les machines de tri sont occupees.");
        return;
    }

    slot[slotn].slot_delivery_id = id;
    slot[slotn].slot_rejected_kg = rejected;
    snprintf(slot[slotn].slot_date, sizeof slot[slotn].slot_date, "%s", date_txt);
    slot[slotn].slot_progress = 0;

    gtk_entry_set_text(GTK_ENTRY(entry_rejected), "0");

    Delivery *d = delivery_find(id);
    if (!d) return;

    guint interval_ms = (guint)(d->quantity_kg * ms_per_kg_per_tick);
    if (interval_ms < 10) interval_ms = 10; 

    slot[slotn].slot_timer_id = g_timeout_add(interval_ms, on_sort_tick, GINT_TO_POINTER(slotn));
    ui_sorting_refresh();

    // int r = sorting_perform(id, rejected, gtk_entry_get_text(GTK_ENTRY(entry_date)));
    // if (r < 0) { ui_error_status(r); return; }
    // gtk_entry_set_text(GTK_ENTRY(entry_rejected), "0");
    // ui_sorting_refresh();
}


static void on_cancel_sort(GtkButton *btn, gpointer user_data)
{
    (void)btn;
    (void)user_data;

    int id = ui_tree_selected_id(tree_pending);
    if (id < 0) {
        ui_message(GTK_MESSAGE_WARNING, "Selectionnez un apport a annuler.");
        return;
    }

    if (!stop_sort_timer(id)) {
        ui_message(GTK_MESSAGE_INFO, "Aucun tri en cours pour cet apport.");
        return;
    }

    ui_sorting_refresh();
}

GtkWidget *ui_sorting_new(void)
{
    static const char *const t1[] = { "ID apport", "Type", "Quantite (kg)", "Date", "Provenance" };  //headers
    static const char *const t2[] = { "ID tri", "Apport", "Type", "Trie (kg)", "Refuse (kg)", "Date" };

    GtkWidget *page = ui_page_box_new();
    GtkWidget *container = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);

    nbMachineDispo = gtk_label_new("");

    gtk_box_pack_start(GTK_BOX(page), container, FALSE, FALSE, 0); 
    gtk_box_pack_start(GTK_BOX(container), nbMachineDispo, FALSE, FALSE, 5);
    gtk_box_pack_start(GTK_BOX(page), gtk_label_new("Apports en attente de tri"), FALSE, FALSE, 0); //gtk_box_pack_start adds a child widget to the container (box) args: box, child elt, expand, fill, padding)
    gtk_box_pack_start(GTK_BOX(page), ui_tree_new(t1, 5, &store_pending, &tree_pending), TRUE, TRUE, 0);

    GtkListStore *old_store = store_pending;
    GType cols[6] = {
        G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING,
        G_TYPE_STRING, G_TYPE_STRING, G_TYPE_INT
    };
    store_pending = gtk_list_store_newv(6, cols);
    gtk_tree_view_set_model(GTK_TREE_VIEW(tree_pending), GTK_TREE_MODEL(store_pending));
    g_object_unref(store_pending);
    (void)old_store;

    GtkCellRenderer *prog_renderer = gtk_cell_renderer_progress_new();
    GtkTreeViewColumn *prog_col = gtk_tree_view_column_new_with_attributes(
        "Progression", prog_renderer, "value", 5, NULL);
    gtk_tree_view_append_column(GTK_TREE_VIEW(tree_pending), prog_col);

    GtkWidget *form = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    entry_rejected = gtk_entry_new(); // barre de saisie
    gtk_entry_set_width_chars(GTK_ENTRY(entry_rejected), 8);
    gtk_entry_set_text(GTK_ENTRY(entry_rejected), "0");
    entry_date = gtk_entry_new();
    gtk_entry_set_width_chars(GTK_ENTRY(entry_date), 10);
    char today[DATE_LEN];
    util_today(today, sizeof today);
    gtk_entry_set_text(GTK_ENTRY(entry_date), today);
    ui_add_field(form, "Quantite refusee (kg) :", entry_rejected);
    ui_add_field(form, "Date :", entry_date);
    GtkWidget *b = gtk_button_new_with_label("Trier l'apport selectionne");
    GtkWidget *b_annuler = gtk_button_new_with_label("Annuler Trie");
    g_signal_connect(b, "clicked", G_CALLBACK(on_sort), NULL);
    g_signal_connect(b_annuler, "clicked", G_CALLBACK(on_cancel_sort), NULL);
    gtk_box_pack_start(GTK_BOX(form), b, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(form), b_annuler, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(page), form, FALSE, FALSE, 0);

    gtk_box_pack_start(GTK_BOX(page), gtk_label_new("Historique des operations de tri"), FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(page), ui_tree_new(t2, 6, &store_history, &tree_history), TRUE, TRUE, 0);
    return page;
}
