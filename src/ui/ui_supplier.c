#include "ui.h"
#include "ui_common.h"
#include "util.h"
#include "undo_stack.h"
#include "supplier.h"
#include <stdio.h>
#include <string.h>

static GtkListStore *store;
static GtkWidget *tree, *entry_name, *entry_contact, *b_undo;

static void ui_undo_btn_sensitivity()
{
    gtk_widget_set_sensitive(b_undo, !PileVide());
}


static void populate_tree_inorder(SupplierNode *node)
{
    if (!node) return;

    populate_tree_inorder(node->left);

    char id_buf[16], nb_buf[16], qty_buf[32];
    snprintf(id_buf, sizeof id_buf, "%d", node->data.id);
    snprintf(nb_buf, sizeof nb_buf, "%d", node->data.nbDelivery);
    snprintf(qty_buf, sizeof qty_buf, "%.2f", node->data.totalQuantity);

    GtkTreeIter it;
    gtk_list_store_append(store, &it);
    gtk_list_store_set(store, &it,
                       0, id_buf,
                       1, node->data.name,
                       2, node->data.contact,
                       3, nb_buf,
                       4, qty_buf,
                       -1);

    populate_tree_inorder(node->right);
}

void ui_suppliers_refresh(void)
{
    gtk_list_store_clear(store);
    ui_undo_btn_sensitivity();
    populate_tree_inorder(supplier_root_get());
}

static void on_select(GtkTreeSelection *sel, gpointer data)
{
    (void)sel;
    (void)data;

    int id = ui_tree_selected_id(tree);
    if (id < 0) return;

    SupplierNode *found = supplier_search(supplier_root_get(), id);
    if (!found) return;

    gtk_entry_set_text(GTK_ENTRY(entry_name), found->data.name);
    gtk_entry_set_text(GTK_ENTRY(entry_contact), found->data.contact);
}

static int read_form(const char **name, const char **contact)
{
    *name = gtk_entry_get_text(GTK_ENTRY(entry_name));
    *contact = gtk_entry_get_text(GTK_ENTRY(entry_contact));

    if (!**name || !**contact) {
        ui_message(GTK_MESSAGE_WARNING, "Veuillez renseigner le nom et le contact.");
        return 0;
    }
    if (util_check_contact(*contact)<0){
        ui_error_status(util_check_contact(*contact));
        return 0;
    }
    return 1;
}

static void on_add(GtkButton *b, gpointer data){
    (void)b;
    (void)data;

    const char *name, *contact;
    if (!read_form(&name, &contact)) return;

    int r = supplier_add_entry(name, contact);
    if (r < 0) {
        ui_error_status(r);
        return;
    }

    gtk_entry_set_text(GTK_ENTRY(entry_name), "");
    gtk_entry_set_text(GTK_ENTRY(entry_contact), "");
    ui_undo_btn_sensitivity();
    ui_suppliers_refresh();
}

static void on_update(GtkButton *b, gpointer data)
{
    (void)b;
    (void)data;

    int id = ui_tree_selected_id(tree);
    if (id < 0) {
        ui_message(GTK_MESSAGE_WARNING, "Selectionnez un fournisseur dans la liste.");
        return;
    }

    const char *name, *contact;
    if (!read_form(&name, &contact)) return;

    int r = supplier_update_entry(id, name, contact,1);
    if (r < 0) {
        ui_error_status(r);
        return;
    }
    ui_undo_btn_sensitivity();
    ui_suppliers_refresh();
}

static void on_remove(GtkButton *b, gpointer data)
{
    (void)b;
    (void)data;

    int id = ui_tree_selected_id(tree);
    if (id < 0) {
        ui_message(GTK_MESSAGE_WARNING, "Selectionnez un fournisseur dans la liste.");
        return;
    }

    SupplierNode *found = supplier_search(supplier_root_get(), id);
    if (!found) {
        ui_message(GTK_MESSAGE_WARNING, "Fournisseur introuvable.");
        return;
    }

    if (found->data.nbDelivery > 0) {
        ui_message(GTK_MESSAGE_WARNING,
                   "Ce fournisseur a deja des apports : suppression impossible.");
        return;
    }

    SupplierNode *root = supplier_root_get();
    int r = supplier_delete(&root, id,1);
    if (r < 0) {
        ui_error_status(r);
        return;
    }
    supplier_root_set(root);
    ui_undo_btn_sensitivity();
    ui_suppliers_refresh();
}


static void on_undo(GtkButton *b, gpointer data)
{
    (void)b; (void)data;
    int r;
    if(sommetClass()==SUPPLIER){
        r = supplier_undo();
    }else if(sommetClass()==WASTE){
        r = waste_type_undo();
    }else r = ERR_STATE;
    if (r == ERR_STATE) {
        ui_message(GTK_MESSAGE_INFO, "Aucune action a annuler.");
        return;
    }
    if (r < 0) {
        ui_error_status(r);
        return;
    }
    ui_suppliers_refresh();
    ui_undo_btn_sensitivity();


}

GtkWidget *ui_suppliers_new(void)
{
    static const char *const titles[] = {
        "ID", "Nom", "Contact", "Nb apports", "Quantite totale (kg)"
    };

    GtkWidget *page = ui_page_box_new();
    GtkWidget *search = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(search),"Chercher");
    gtk_entry_set_icon_from_icon_name(GTK_ENTRY(search), GTK_ENTRY_ICON_SECONDARY, "edit-find-symbolic");
    gtk_box_pack_start(GTK_BOX(page), search, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(page), ui_tree_new(titles, 5, &store, &tree), TRUE, TRUE, 0);

    g_signal_connect(gtk_tree_view_get_selection(GTK_TREE_VIEW(tree)),
                     "changed", G_CALLBACK(on_select), NULL);

    GtkWidget *form = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    entry_name = gtk_entry_new();
    entry_contact = gtk_entry_new();
    ui_add_field(form, "Nom :", entry_name);
    ui_add_field(form, "Contact :", entry_contact);
    gtk_box_pack_start(GTK_BOX(page), form, FALSE, FALSE, 0);

    GtkWidget *btns = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    GtkWidget *b_add = gtk_button_new_with_label("Ajouter");
    GtkWidget *b_upd = gtk_button_new_with_label("Modifier la selection");
    GtkWidget *b_del = gtk_button_new_with_label("Supprimer la selection");    
    b_undo = gtk_button_new_with_label("Annuler");

    g_signal_connect(b_undo, "clicked", G_CALLBACK(on_undo), NULL);
    g_signal_connect(b_add, "clicked", G_CALLBACK(on_add), NULL);
    g_signal_connect(b_upd, "clicked", G_CALLBACK(on_update), NULL);
    g_signal_connect(b_del, "clicked", G_CALLBACK(on_remove), NULL);
    ui_undo_btn_sensitivity();

    gtk_box_pack_start(GTK_BOX(btns), b_undo, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(btns), b_add, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(btns), b_upd, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(btns), b_del, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(page), btns, FALSE, FALSE, 0);

    return page;
}