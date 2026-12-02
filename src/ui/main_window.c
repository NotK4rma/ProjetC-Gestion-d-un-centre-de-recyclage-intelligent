#include "ui.h"
#include "ui_common.h"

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
    case 4: ui_stats_refresh();      break;
    }
}

void ui_main_window_show(GtkApplication *app)
{
    GtkWidget *win = gtk_application_window_new(app);
    gtk_window_set_title(GTK_WINDOW(win), "Centre de recyclage");
    gtk_window_set_default_size(GTK_WINDOW(win), 900, 560);
    ui_set_parent(GTK_WINDOW(win));

    GtkWidget *nb = gtk_notebook_new();
    gtk_notebook_append_page(GTK_NOTEBOOK(nb), ui_types_new(),      gtk_label_new("Types de dechets"));
    gtk_notebook_append_page(GTK_NOTEBOOK(nb), ui_deliveries_new(), gtk_label_new("Apports"));
    gtk_notebook_append_page(GTK_NOTEBOOK(nb), ui_sorting_new(),    gtk_label_new("Tri"));
    gtk_notebook_append_page(GTK_NOTEBOOK(nb), ui_queue_new(),      gtk_label_new("File de traitement"));
    gtk_notebook_append_page(GTK_NOTEBOOK(nb), ui_stats_new(),      gtk_label_new("Statistiques"));
    g_signal_connect(nb, "switch-page", G_CALLBACK(on_switch_page), NULL);

    gtk_container_add(GTK_CONTAINER(win), nb);
    ui_types_refresh();
    gtk_widget_show_all(win);
}
