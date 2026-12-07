#include "ui_common.h"
#include "common.h"
#include "waste_type.h"
#include "supplier.h"
#include <stdio.h>
#include <stdlib.h>

static GtkWindow *parent_win = NULL;

void ui_set_parent(GtkWindow *w) { parent_win = w; }

void ui_message(GtkMessageType type, const char *text)
{
    GtkWidget *d = gtk_message_dialog_new(parent_win, GTK_DIALOG_MODAL, type,
                                          GTK_BUTTONS_OK, "%s", text);
    gtk_dialog_run(GTK_DIALOG(d));
    gtk_widget_destroy(d);
}

gboolean ui_warning(const char *text){
    GtkWidget *d = gtk_message_dialog_new(
        parent_win,
        GTK_DIALOG_MODAL,
        GTK_MESSAGE_WARNING,
        GTK_BUTTONS_NONE,
        "%s",
        text
    );

    gtk_dialog_add_button(GTK_DIALOG(d), "Annuler", GTK_RESPONSE_CANCEL);
    gtk_dialog_add_button(GTK_DIALOG(d), "Continuer", GTK_RESPONSE_OK);

    gtk_dialog_set_default_response(GTK_DIALOG(d), GTK_RESPONSE_CANCEL);

    gint resp = gtk_dialog_run(GTK_DIALOG(d));
    gtk_widget_destroy(d);

    return resp == GTK_RESPONSE_OK;
}

void ui_error_status(int status){
    const char *msg;
    switch (status) {
    case ERR_INVALID:   msg = "Donnees invalides (champ vide, valeur incorrecte ou doublon)."; break;
    case ERR_NOT_FOUND: msg = "Element introuvable."; break;
    case ERR_STATE:     msg = "Operation impossible dans l'etat actuel."; break;
    case ERR_MEMORY:    msg = "Memoire insuffisante."; break;
    case ERR_SAVE:      msg = "Echec Lors de l'enregistrement ou chargement."; break;
    case ERR_DATE:      msg = "Date errone. Format de date est: AAAA-MM-JJ"; break;
    case ERR_CONTACT:   msg = "Contacte errone. Le contact est un numero de 8 chiffre."; break;
    default:            msg = "Erreur inconnue."; break;
    }
    ui_message(GTK_MESSAGE_ERROR, msg);
}

GtkWidget *ui_page_box_new(void)  //creates a vertical container 8px space between child elements
{
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_container_set_border_width(GTK_CONTAINER(box), 10); 
    return box;
}

GtkWidget *ui_tree_new(const char *const titles[], int n,              //creates a table view (tree)
                       GtkListStore **store, GtkWidget **tree)
{
    GType *types = g_newa(GType, n);
    for (int i = 0; i < n; i++) types[i] = G_TYPE_STRING;

    *store = gtk_list_store_newv(n, types);
    *tree = gtk_tree_view_new_with_model(GTK_TREE_MODEL(*store));
    g_object_unref(*store);                         /* le tree garde la reference */

    for (int i = 0; i < n; i++) {
        GtkCellRenderer *r = gtk_cell_renderer_text_new();
        GtkTreeViewColumn *c =
            gtk_tree_view_column_new_with_attributes(titles[i], r, "text", i, NULL);
        gtk_tree_view_column_set_resizable(c, TRUE);
        gtk_tree_view_append_column(GTK_TREE_VIEW(*tree), c);
    }

    GtkWidget *sw = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(sw),
                                   GTK_POLICY_AUTOMATIC, GTK_POLICY_AUTOMATIC);
    gtk_scrolled_window_set_shadow_type(GTK_SCROLLED_WINDOW(sw), GTK_SHADOW_IN);
    gtk_container_add(GTK_CONTAINER(sw), *tree);
    gtk_widget_set_vexpand(sw, TRUE);
    return sw;
}

int ui_tree_selected_id(GtkWidget *tree) //returns row id
{
    GtkTreeSelection *sel = gtk_tree_view_get_selection(GTK_TREE_VIEW(tree));
    GtkTreeModel *model;
    GtkTreeIter it;
    if (!gtk_tree_selection_get_selected(sel, &model, &it)) return -1;
    char *s = NULL;
    gtk_tree_model_get(model, &it, 0, &s, -1);
    int id = s ? atoi(s) : -1;
    g_free(s);
    return id;
}

void ui_add_field(GtkWidget *hbox, const char *label, GtkWidget *w) // creates a label followed by an input 
{
    gtk_box_pack_start(GTK_BOX(hbox), gtk_label_new(label), FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(hbox), w, FALSE, FALSE, 0);
}

void ui_types_combo_fill(GtkComboBoxText *combo)
{
    char *prev = g_strdup(gtk_combo_box_get_active_id(GTK_COMBO_BOX(combo)));
    gtk_combo_box_text_remove_all(combo);
    for (WasteType *t = waste_type_first(); t; t = t->next) {
        char id[16];
        snprintf(id, sizeof id, "%d", t->id);
        gtk_combo_box_text_append(combo, id, t->name);
    }
    if (prev) gtk_combo_box_set_active_id(GTK_COMBO_BOX(combo), prev);
    if (gtk_combo_box_get_active(GTK_COMBO_BOX(combo)) < 0)
        gtk_combo_box_set_active(GTK_COMBO_BOX(combo), 0);
    g_free(prev);
}

static void append_supplier_nodes_inorder(GtkComboBoxText *combo, const SupplierNode *node)
{
    if (!node) return;

    append_supplier_nodes_inorder(combo, node->left);

    char id[16];
    snprintf(id, sizeof id, "%d", node->data.id);
    gtk_combo_box_text_append(combo, id, node->data.name);

    append_supplier_nodes_inorder(combo, node->right);
}

void ui_suppliers_combo_fill(GtkComboBoxText *combo)
{
    if (!combo) return;

    char *prev = g_strdup(gtk_combo_box_get_active_id(GTK_COMBO_BOX(combo)));
    gtk_combo_box_text_remove_all(combo);

    append_supplier_nodes_inorder(combo, supplier_root_get());

    if (prev) {
        gtk_combo_box_set_active_id(GTK_COMBO_BOX(combo), prev);
    }
    if (gtk_combo_box_get_active(GTK_COMBO_BOX(combo)) < 0 &&
        gtk_tree_model_iter_n_children(gtk_combo_box_get_model(GTK_COMBO_BOX(combo)), NULL) > 0) {
        gtk_combo_box_set_active(GTK_COMBO_BOX(combo), 0);
    }

    g_free(prev);
}
