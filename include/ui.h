#ifndef UI_H
#define UI_H
#include <gtk/gtk.h>

//*_new construction *_refresh mise ajour des view
GtkWidget *ui_types_new(void);
void ui_types_refresh(void);
GtkWidget *ui_deliveries_new(void);
void ui_deliveries_refresh(void);
GtkWidget *ui_sorting_new(void);     
void ui_sorting_refresh(void);
GtkWidget *ui_queue_new(void);       
void ui_queue_refresh(void);
GtkWidget *ui_stats_new(void);       
void ui_stats_refresh(void);
GtkWidget *ui_suppliers_new(void);       
void ui_suppliers_refresh(void);

void ui_main_window_show(GtkApplication *app);

#endif
