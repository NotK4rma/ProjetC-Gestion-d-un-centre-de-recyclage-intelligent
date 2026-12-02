#include "ui.h"
#include "ui_common.h"
#include "waste_type.h"
#include "delivery.h"
#include "sorting.h"
#include "util.h"
#include <stdio.h>

static GtkListStore *store_pending, *store_history;
static GtkWidget *tree_pending, *tree_history, *entry_rejected, *entry_date;

static const char *type_name(int id)
{
    WasteType *t = waste_type_find(id);
    return t ? t->name : "?";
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
        gtk_list_store_set(store_pending, &it, 0, id, 1, type_name(d->type_id),  //sets the values for said row
                           2, qty, 3, d->date, 4, d->source, -1);  //-1 acts as the terminator to indicate end of the couple (column,value)
    }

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
    int id = ui_tree_selected_id(tree_pending); //returns id of the row
    if (id < 0) { ui_message(GTK_MESSAGE_WARNING, "Selectionnez un apport a trier."); return; }

    double rejected = 0;
    const char *txt = gtk_entry_get_text(GTK_ENTRY(entry_rejected));
    if (*txt && !util_parse_double(txt, &rejected)) {
        ui_message(GTK_MESSAGE_WARNING, "Quantite refusee invalide.");
        return;
    }
    int r = sorting_perform(id, rejected, gtk_entry_get_text(GTK_ENTRY(entry_date)));
    if (r < 0) { ui_error_status(r); return; }
    gtk_entry_set_text(GTK_ENTRY(entry_rejected), "0");
    ui_sorting_refresh();
}

GtkWidget *ui_sorting_new(void)
{
    static const char *const t1[] = { "ID apport", "Type", "Quantite (kg)", "Date", "Provenance" };  //headers
    static const char *const t2[] = { "ID tri", "Apport", "Type", "Trie (kg)", "Refuse (kg)", "Date" };

    GtkWidget *page = ui_page_box_new();
    gtk_box_pack_start(GTK_BOX(page), gtk_label_new("Apports en attente de tri"), FALSE, FALSE, 0); //gtk_box_pack_start adds a child widget to the container (box) args: box, child elt, expand, fill, padding)
    gtk_box_pack_start(GTK_BOX(page), ui_tree_new(t1, 5, &store_pending, &tree_pending), TRUE, TRUE, 0);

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
    g_signal_connect(b, "clicked", G_CALLBACK(on_sort), NULL);
    gtk_box_pack_start(GTK_BOX(form), b, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(page), form, FALSE, FALSE, 0);

    gtk_box_pack_start(GTK_BOX(page), gtk_label_new("Historique des operations de tri"), FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(page), ui_tree_new(t2, 6, &store_history, &tree_history), TRUE, TRUE, 0);
    return page;
}
