#ifndef TITLE_H
#define TITLE_H

#include <gtk/gtk.h>

void set_background_pattern(GtkWidget *widget);
void on_new_clicked(GtkWidget *widget, gpointer data);
void on_continue_clicked(GtkWidget *widget, gpointer data);
void on_load_clicked(GtkWidget *widget, gpointer data);
void on_exit_clicked(GtkWidget *widget, gpointer data);
void create_main_window_800x600(GtkWidget *window);
const char *load_error_text(int err);

#endif // TITLE_H
