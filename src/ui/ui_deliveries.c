#include "ui.h"
#include "ui_common.h"
#include "waste_type.h"
#include "delivery.h"
#include "supplier.h"
#include "util.h"
#include <stdio.h>

static GtkListStore *store;
static GtkWidget *tree, *combo_type, *entry_qty, *entry_date, *entry_source, *combo_supplier;

static char * statusDelivery(Delivery *d){
    switch (d->status){
    case DELIVERY_RECEIVED:
        return "Recu";
        break;

    case DELIVERY_SORTED:
        return "Trie";
        break;

    case DELIVERY_TREATED:
        return "Traite";
        break;
    
    default:
        return "-";
        break;
    }
}

void ui_deliveries_refresh(void)
{
    ui_types_combo_fill(GTK_COMBO_BOX_TEXT(combo_type));
    ui_suppliers_combo_fill(GTK_COMBO_BOX_TEXT(combo_supplier));
    gtk_list_store_clear(store);
    for (Delivery *d = delivery_first(); d; d = d->next) {
        WasteType *t = waste_type_find(d->type_id);
        char id[16], qty[32];
        snprintf(id, sizeof id, "%d", d->id);
        snprintf(qty, sizeof qty, "%.2f", d->quantity_kg);
        GtkTreeIter it;
        gtk_list_store_append(store, &it);
        gtk_list_store_set(store, &it, 0, id, 1, t ? t->name : "?", 2, qty,
                           3, d->date, 4, d->source,
                        //    5, d->status == DELIVERY_RECEIVED ? "Recu" : "Trie", -1);
                           5, statusDelivery(d), -1);
    }
}

static void on_add(GtkButton *b, gpointer data)
{
    (void)b; (void)data;
    const char *tid = gtk_combo_box_get_active_id(GTK_COMBO_BOX(combo_type));
    const char *sid = gtk_combo_box_get_active_id(GTK_COMBO_BOX(combo_supplier));
    if (!tid) { ui_message(GTK_MESSAGE_WARNING, "Creez d'abord un type de dechet."); return; }
    if (!sid) { ui_message(GTK_MESSAGE_WARNING, "Creez d'abord un Fournisseur."); return; }

    double qty;
    if (!util_parse_double(gtk_entry_get_text(GTK_ENTRY(entry_qty)), &qty)) {
        ui_message(GTK_MESSAGE_WARNING, "Quantite invalide.");
        return;
    }
    int r = delivery_add(atoi(tid), qty,
                         gtk_entry_get_text(GTK_ENTRY(entry_date)),
                        //  gtk_entry_get_text(GTK_ENTRY(entry_source)));
                         gtk_combo_box_text_get_active_text(GTK_COMBO_BOX_TEXT(combo_supplier)));
    if (r < 0) { ui_error_status(r); return; }
    gtk_entry_set_text(GTK_ENTRY(entry_qty), "");
    gtk_entry_set_text(GTK_ENTRY(entry_source), "");
    int s = supplier_update_stats(atoi(sid),1, qty);
    if(s<0){ui_error_status(s);delivery_remove(atoi(tid)); return;}
    ui_deliveries_refresh();
}

static void on_remove(GtkButton *b, gpointer data){
    (void)b;
    (void)data;

    int id = ui_tree_selected_id(tree);
    if (id < 0) {
        ui_message(GTK_MESSAGE_WARNING, "Selectionnez un fournisseur dans la liste.");
        return;
    }
    Delivery *d = delivery_find(id);
    int r = delivery_remove(id);
    if(r<0){ui_error_status(r);return;}
    supplier_update_stats(id, -1, d->quantity_kg);
    ui_deliveries_refresh();
}

GtkWidget *ui_deliveries_new(void)
{
    static const char *const titles[] = { "ID", "Type", "Quantite (kg)", "Date", "Provenance", "Statut" };
    GtkWidget *page = ui_page_box_new();
    gtk_box_pack_start(GTK_BOX(page), ui_tree_new(titles, 6, &store, &tree), TRUE, TRUE, 0);

    GtkWidget *form = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    combo_type = gtk_combo_box_text_new();
    combo_supplier = gtk_combo_box_text_new();
    entry_qty = gtk_entry_new();
    gtk_entry_set_width_chars(GTK_ENTRY(entry_qty), 8);
    entry_date = gtk_entry_new();
    gtk_entry_set_width_chars(GTK_ENTRY(entry_date), 10);
    char today[DATE_LEN];
    util_today(today, sizeof today);
    gtk_entry_set_text(GTK_ENTRY(entry_date), today);
    entry_source = gtk_entry_new();
    ui_add_field(form, "Type :", combo_type);
    ui_add_field(form, "Quantite (kg) :", entry_qty);
    ui_add_field(form, "Date :", entry_date);
    // ui_add_field(form, "Provenance :", entry_source);
    ui_add_field(form, "Provenance :", combo_supplier);

    GtkWidget *b = gtk_button_new_with_label("Enregistrer l'apport");
    GtkWidget *b_remove = gtk_button_new_with_label("Supprimer l'apport");
    g_signal_connect(b, "clicked", G_CALLBACK(on_add), NULL);
    g_signal_connect(b_remove, "clicked", G_CALLBACK(on_remove), NULL);
    gtk_box_pack_start(GTK_BOX(form), b, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(form), b_remove, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(page), form, FALSE, FALSE, 0);
    return page;
}
