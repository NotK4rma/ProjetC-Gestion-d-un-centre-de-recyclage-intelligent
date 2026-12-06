#include "ui.h"
#include "ui_common.h"
#include "waste_type.h"
#include "delivery.h"
#include "undo_stack.h"
#include <stdio.h>
#include <string.h>

static GtkListStore *store;
static GtkWidget *tree, *entry_name, *combo_cat, *check_rec;
static GtkWidget *b_undo = NULL;

static const char *CATEGORIES[] = {
    "Plastique", "Papier / Carton", "Verre", "Metal",
    "Organique", "Electronique", "Dangereux", NULL
};

static void ui_undo_btn_sensitivity()
{
    gtk_widget_set_sensitive(b_undo, !PileVide());
}

void ui_types_refresh(void)
{
    gtk_list_store_clear(store);
    for (WasteType *t = waste_type_first(); t; t = t->next) {
        char id[16];
        snprintf(id, sizeof id, "%d", t->id);
        GtkTreeIter it;
        gtk_list_store_append(store, &it);
        gtk_list_store_set(store, &it, 0, id, 1, t->name, 2, t->category,
                           3, t->recyclable ? "Oui" : "Non", -1);
    }
    ui_undo_btn_sensitivity();
}



static void on_select(GtkTreeSelection *sel, gpointer data)
{
    (void)sel; (void)data;
    int id = ui_tree_selected_id(tree);
    if (id < 0) return;
    WasteType *t = waste_type_find(id);
    if (!t) return;

    gtk_entry_set_text(GTK_ENTRY(entry_name), t->name);
    int idx = -1;
    for (int i = 0; CATEGORIES[i]; i++)
        if (strcmp(CATEGORIES[i], t->category) == 0) idx = i;
    gtk_combo_box_set_active(GTK_COMBO_BOX(combo_cat), idx);
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(check_rec), t->recyclable);
}

static int read_form(const char **name, char **cat, int *rec)
{
    *name = gtk_entry_get_text(GTK_ENTRY(entry_name));
    *cat = gtk_combo_box_text_get_active_text(GTK_COMBO_BOX_TEXT(combo_cat));
    *rec = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(check_rec));
    if (!*cat) {
        ui_message(GTK_MESSAGE_WARNING, "Choisissez une categorie.");
        return 0;
    }
    return 1;
}

static void on_add(GtkButton *b, gpointer data)
{
    (void)b; (void)data;
    const char *name; char *cat; int rec;
    if (!read_form(&name, &cat, &rec)) return;
    int r = waste_type_add(name, cat, rec);
    g_free(cat);
    if (r < 0) { ui_error_status(r); return; }
    gtk_entry_set_text(GTK_ENTRY(entry_name), "");
    ui_types_refresh();
    ui_undo_btn_sensitivity();

}

static void on_update(GtkButton *b, gpointer data)
{
    (void)b; (void)data;
    int id = ui_tree_selected_id(tree);
    if (id < 0) { ui_message(GTK_MESSAGE_WARNING, "Selectionnez un type dans la liste."); return; }
    const char *name; char *cat; int rec;
    if (!read_form(&name, &cat, &rec)) return;
    int r = waste_type_update(id, name, cat, rec,1);
    g_free(cat);
    if (r < 0) { ui_error_status(r); return; }
    ui_types_refresh();
    ui_undo_btn_sensitivity();

}

static void on_remove(GtkButton *b, gpointer data)
{
    (void)b; (void)data;
    int id = ui_tree_selected_id(tree);
    if (id < 0) { ui_message(GTK_MESSAGE_WARNING, "Selectionnez un type dans la liste."); return; }
    if (delivery_count_for_type(id) > 0) {
        ui_message(GTK_MESSAGE_WARNING, "Ce type est deja utilise par des apports : suppression impossible.");
        return;
    }
    waste_type_remove(id,1);
    ui_types_refresh();
    ui_undo_btn_sensitivity();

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
    ui_types_refresh();
    ui_undo_btn_sensitivity();


}



GtkWidget *ui_types_new(void)
{
    static const char *const titles[] = { "ID", "Nom", "Categorie", "Recyclable" };
    GtkWidget *page = ui_page_box_new();
    gtk_box_pack_start(GTK_BOX(page), ui_tree_new(titles, 4, &store, &tree), TRUE, TRUE, 0);
    g_signal_connect(gtk_tree_view_get_selection(GTK_TREE_VIEW(tree)),
                     "changed", G_CALLBACK(on_select), NULL);

    GtkWidget *form = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    entry_name = gtk_entry_new();
    combo_cat = gtk_combo_box_text_new();
    for (int i = 0; CATEGORIES[i]; i++)
        gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(combo_cat), CATEGORIES[i]);
    check_rec = gtk_check_button_new_with_label("Recyclable");
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(check_rec), TRUE);
    ui_add_field(form, "Nom :", entry_name);
    ui_add_field(form, "Categorie :", combo_cat);
    gtk_box_pack_start(GTK_BOX(form), check_rec, FALSE, FALSE, 0);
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
    gtk_box_pack_start(GTK_BOX(btns), b_undo, FALSE, FALSE, 0);
    ui_undo_btn_sensitivity();
    gtk_box_pack_start(GTK_BOX(btns), b_add, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(btns), b_upd, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(btns), b_del, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(page), btns, FALSE, FALSE, 0);
    return page;
}
