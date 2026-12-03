#include "ui.h"
#include "ui_common.h"
#include "storage.h"

/* Les donnees peuvent changer depuis un autre onglet : on rafraichit
 * l'onglet qui devient visible. */
static void on_switch_page(GtkNotebook *nb, GtkWidget *page, guint n, gpointer data)
{
    (void)nb; (void)page; (void)data;
    switch (n) {
    case 0: ui_types_refresh();      break;
    case 1: ui_deliveries_refresh(); break;
    case 2: ui_sorting_refresh();    break;
    case 3: ui_queue_refresh();      break;
    case 4: ui_suppliers_refresh();  break;
    case 5: ui_stats_refresh();      break;
    }
}


static void on_save(GtkButton *b, gpointer data){
    (void)b;(void)data;
    gboolean w = ui_warning("L'enregisrement ecrase toutes les donnes qui existe deja dans le fichier. Continuer?");
    if (w){
        int s = storage_save_all();
        if (s<0) ui_error_status(s);
    }
}

static void on_load(GtkButton *b, gpointer data){
    (void)b;(void)data;
    gboolean w = ui_warning("Chargement du fichier ecrase les donnees afficher maintenant. Continuer?"); 
    if(w){
        int s = storage_load_all();
        if (s<0) ui_error_status(s);
        else{    
            ui_types_refresh();
            ui_deliveries_refresh();
            ui_sorting_refresh();
            ui_queue_refresh();
            ui_suppliers_refresh();
            ui_stats_refresh();
        }
    }

}

void ui_main_window_show(GtkApplication *app)
{
    GtkWidget *win = gtk_application_window_new(app);
    gtk_window_set_title(GTK_WINDOW(win), "Centre de recyclage");
    gtk_window_set_default_size(GTK_WINDOW(win), 900, 560);
    GError *err = NULL;
    if (!gtk_window_set_icon_from_file(GTK_WINDOW(win), "CiCon.ico", &err)) {
        g_warning("Could not load window icon: %s", err->message);
        g_clear_error(&err);
    }    
    ui_set_parent(GTK_WINDOW(win));



    GtkWidget *nb = gtk_notebook_new();
    gtk_notebook_append_page(GTK_NOTEBOOK(nb), ui_types_new(),      gtk_label_new("Types de dechets"));
    gtk_notebook_append_page(GTK_NOTEBOOK(nb), ui_deliveries_new(), gtk_label_new("Apports"));
    gtk_notebook_append_page(GTK_NOTEBOOK(nb), ui_sorting_new(),    gtk_label_new("Tri"));
    gtk_notebook_append_page(GTK_NOTEBOOK(nb), ui_queue_new(),      gtk_label_new("File de traitement"));
    gtk_notebook_append_page(GTK_NOTEBOOK(nb), ui_suppliers_new(),      gtk_label_new("Fournisseurs"));
    gtk_notebook_append_page(GTK_NOTEBOOK(nb), ui_stats_new(),      gtk_label_new("Statistiques"));


    GtkWidget *actions = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    gtk_container_set_border_width(GTK_CONTAINER(actions), 4); 
    // gtk_widget_set_margin_start(actions, 8);
    GtkWidget *b_save = gtk_button_new_with_label("Enregistrer");
    GtkWidget *b_load = gtk_button_new_with_label("Charger");
    gtk_box_pack_start(GTK_BOX(actions), b_save, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(actions), b_load, FALSE, FALSE, 0);
    gtk_notebook_set_action_widget(GTK_NOTEBOOK(nb), actions, GTK_PACK_END);

    gtk_widget_show_all(actions);
    // gtk_widget_show(b_load);
    g_signal_connect(nb, "switch-page", G_CALLBACK(on_switch_page), NULL);
    g_signal_connect(b_save,"clicked",G_CALLBACK(on_save),NULL);
    g_signal_connect(b_load,"clicked",G_CALLBACK(on_load),NULL);
    gtk_container_add(GTK_CONTAINER(win), nb);
    ui_types_refresh();
    gtk_widget_show_all(win);
}
