#include "ui.h"
#include "ui_common.h"
#include "stats.h"
#include <stdio.h>

static GtkListStore *store;
static GtkWidget *tree, *label_global, *label_global_apport, *label_global_source;

void ui_stats_refresh(void)
{
    Stats s;
    gtk_list_store_clear(store);
    if (stats_compute(&s) != OK) return;

    char txt[256];
    snprintf(txt, sizeof txt,
             "Recu : %.2f kg   |   Trie : %.2f kg   |   Refuse : %.2f kg   |   "
             "Traite : %.2f kg   |   En attente : %.2f kg   |   Taux de recyclage : %.1f %%",
             s.received, s.sorted, s.rejected, s.treated, s.pending, s.recycling_rate);
    gtk_label_set_text(GTK_LABEL(label_global), txt);

    char txt_apport[256];
    snprintf(txt_apport, sizeof txt,
             "Nombre d'apports en attente de Trie : %d   |   Nombre d'apports Trie : %d   |   Nombre d'apports traites : %d   |   "
             "Nombre d'apports totales : %d   ",
             s.nbApport, s.nbTrie, s.nbTraite, s.nbTotale);
    gtk_label_set_text(GTK_LABEL(label_global_apport), txt_apport);

    char txt_sources[256];
    snprintf(txt_sources, sizeof txt,
             "Nombre de type de dechets : %d   |   Nombre de fournisseurs : %d   ",
             s.nb_types, s.nb_fourn);
    gtk_label_set_text(GTK_LABEL(label_global_source), txt_sources);

    for (int i = 0; i < s.nb_types; i++) {
        TypeStats *t = &s.per_type[i];
        char v[5][32];
        snprintf(v[0], 32, "%.2f", t->received);
        snprintf(v[1], 32, "%.2f", t->sorted);
        snprintf(v[2], 32, "%.2f", t->rejected);
        snprintf(v[3], 32, "%.2f", t->treated);
        snprintf(v[4], 32, "%.2f", t->pending);
        GtkTreeIter it;
        gtk_list_store_append(store, &it);
        gtk_list_store_set(store, &it, 0, t->name, 1, v[0], 2, v[1], 3, v[2], 4, v[3], 5, v[4], -1);
    }
    stats_free(&s);

}

GtkWidget *ui_stats_new(void)
{
    static const char *const titles[] = { "Type", "Recu (kg)", "Trie (kg)", "Refuse (kg)", "Traite (kg)", "En attente (kg)" };
    GtkWidget *page = ui_page_box_new();
    label_global = gtk_label_new("");
    label_global_apport = gtk_label_new("");
    label_global_source = gtk_label_new("");
    gtk_label_set_line_wrap(GTK_LABEL(label_global), TRUE);
    gtk_label_set_xalign(GTK_LABEL(label_global), 0.0f);
    gtk_label_set_line_wrap(GTK_LABEL(label_global_source), TRUE);
    gtk_label_set_xalign(GTK_LABEL(label_global_source), 0);
    gtk_label_set_line_wrap(GTK_LABEL(label_global_apport), TRUE);
    gtk_label_set_xalign(GTK_LABEL(label_global_apport), 0);
    gtk_box_pack_start(GTK_BOX(page), label_global, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(page), label_global_apport, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(page), label_global_source, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(page), ui_tree_new(titles, 6, &store, &tree), TRUE, TRUE, 0);
    return page;
}
