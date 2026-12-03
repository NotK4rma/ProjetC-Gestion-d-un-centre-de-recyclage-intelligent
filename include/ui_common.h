#ifndef UI_COMMON_H
#define UI_COMMON_H
#include <gtk/gtk.h>

void       ui_set_parent(GtkWindow *w);
void       ui_message(GtkMessageType type, const char *text);
void       ui_error_status(int status);                 /* message selon le code Status */
GtkWidget *ui_page_box_new(void);                       /* conteneur vertical d'un onglet */
GtkWidget *ui_tree_new(const char *const titles[], int n,
                       GtkListStore **store, GtkWidget **tree);
int        ui_tree_selected_id(GtkWidget *tree);        /* colonne 0 -> int, -1 si rien */
void       ui_add_field(GtkWidget *hbox, const char *label, GtkWidget *w);
void       ui_types_combo_fill(GtkComboBoxText *combo); /* remplit avec les types de dechets */
gboolean   ui_warning(const char *text);
void       ui_suppliers_combo_fill(GtkComboBoxText *combo); 

#endif
