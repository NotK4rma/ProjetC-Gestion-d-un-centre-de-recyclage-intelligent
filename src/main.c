#include <gtk/gtk.h>
#include "ui.h"
#include "waste_type.h"
#include "delivery.h"
#include "sorting.h"
#include "treatment_queue.h"

static void on_activate(GtkApplication *app, gpointer data)
{
    (void)data;
    ui_main_window_show(app);
}

int main(int argc, char **argv)
{
#if GLIB_CHECK_VERSION(2, 74, 0)
    GtkApplication *app = gtk_application_new("tn.ensi.recyclage", G_APPLICATION_DEFAULT_FLAGS);
#else
    GtkApplication *app = gtk_application_new("tn.ensi.recyclage", G_APPLICATION_FLAGS_NONE);
#endif
    g_signal_connect(app, "activate", G_CALLBACK(on_activate), NULL);
    int status = g_application_run(G_APPLICATION(app), argc, argv);
    g_object_unref(app);

    queue_free_all();
    sorting_free_all();
    delivery_free_all();
    waste_type_free_all();
    return status;
}
