#include "ui.h"
#include "ui_common.h"
#include "waste_type.h"
#include "treatment_queue.h"
#include <stdio.h>

static GtkListStore *store;
static GtkWidget *tree, *label_info;

void ui_queue_refresh(void)
{
    gtk_list_store_clear(store);
    int pos = 1;
    for (Batch *b = queue_front(); b; b = b->next, pos++) {
        WasteType *t = waste_type_find(b->type_id);
        char p[16], id[16], dl[16], q[32];
        snprintf(p, sizeof p, "%d", pos);
        snprintf(id, sizeof id, "%d", b->id);
        snprintf(dl, sizeof dl, "%d", b->delivery_id);
        snprintf(q, sizeof q, "%.2f", b->quantity_kg);
        GtkTreeIter it;
        gtk_list_store_append(store, &it);
        gtk_list_store_set(store, &it, 0, p, 1, id, 2, dl, 3, t ? t->name : "?", 4, q, -1);
    }
    char txt[64];
    snprintf(txt, sizeof txt, "Lots en attente : %d", queue_size());
    gtk_label_set_text(GTK_LABEL(label_info), txt);
}

static void on_treat(GtkButton *b, gpointer data)
{
    (void)b; (void)data;
    int r = queue_treat_next();
    if (r < 0) {
        ui_message(GTK_MESSAGE_INFO, "La file de traitement est vide.");
        return;
    }
    ui_queue_refresh();
}

GtkWidget *ui_queue_new(void)
{
    static const char *const titles[] = { "Position", "Lot", "Apport", "Type", "Quantite (kg)" };
    GtkWidget *page = ui_page_box_new();
    gtk_box_pack_start(GTK_BOX(page), ui_tree_new(titles, 5, &store, &tree), TRUE, TRUE, 0);

    GtkWidget *row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    label_info = gtk_label_new("");
    GtkWidget *b = gtk_button_new_with_label("Traiter le lot en tete de file");
    g_signal_connect(b, "clicked", G_CALLBACK(on_treat), NULL);
    gtk_box_pack_start(GTK_BOX(row), b, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(row), label_info, FALSE, FALSE, 12);
    gtk_box_pack_start(GTK_BOX(page), row, FALSE, FALSE, 0);
    return page;
}
