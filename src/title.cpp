#include "helper.h"
#include <glib-object.h>
#include <title.h>
#include <unistd.h>
#include <gtk/gtk.h>

void set_background_pattern(GtkWidget *widget) {
  // Debug: Print current working directory to console

  gchar *path = resource_path("resources/BITMAP/BITMAP_SCREEN50BMP.png");
  gchar *uri = g_filename_to_uri(
      path, NULL, NULL); // file:///...., handles spaces and Windows paths
                         //
  GtkCssProvider *provider = gtk_css_provider_new();

  gchar *css = g_strdup_printf(
      "* { background-image: url('%s'); background-repeat: repeat; "
      "background-color: black; }",
      uri);

  GError *error = NULL;

  gtk_css_provider_load_from_data(provider, css, -1, &error);

  if (error) {
    g_warning("CSS Error: %s", error->message);
    g_error_free(error);
  }

  gtk_style_context_add_provider(gtk_widget_get_style_context(widget),
                                 GTK_STYLE_PROVIDER(provider),
                                 GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);

  g_object_unref(provider); // The style context now owns the reference so unref

  g_free(css);
  g_free(uri);
  g_free(path);
}

void on_new_clicked(GtkWidget *widget, gpointer data) {
  GtkWidget *current_window = gtk_widget_get_toplevel(widget);

  gtk_widget_hide(current_window);
  // show_galaxy_map();

  g_print("Button %s clicked\n", (char *)data);
}

void on_continue_clicked(GtkWidget *widget, gpointer data) {
  GtkWidget *current_window = gtk_widget_get_toplevel(widget);

  gtk_widget_hide(current_window);
  // show_galaxy_map();

  g_print("Button %s clicked\n", (char *)data);
}

void on_load_clicked(GtkWidget *widget, gpointer data) {
  GtkWidget *current_window = gtk_widget_get_toplevel(widget);

  gtk_widget_hide(current_window);
  // show_galaxy_map();

  g_print("Button %s clicked\n", (char *)data);
}

void on_exit_clicked(GtkWidget *widget, gpointer data) {
  GtkWidget *current_window = gtk_widget_get_toplevel(widget);

  gtk_widget_hide(current_window);
  // show_galaxy_map();

  g_print("Button %s clicked\n", (char *)data);
}

void create_main_window_800x600(GtkWidget *window) {

  gtk_window_set_title(GTK_WINDOW(window), "Stars Legacy Port");
  gtk_window_set_default_size(GTK_WINDOW(window), 640, 480);

  GtkWidget *overlay = gtk_overlay_new();
  gtk_container_add(GTK_CONTAINER(window), overlay);
  gtk_widget_set_size_request(overlay, 800, 600);
  set_background_pattern(overlay);

  GtkWidget *fixed = gtk_fixed_new();
  gtk_widget_set_size_request(fixed, 800, 600);
  gtk_container_add(GTK_CONTAINER(overlay), fixed);

  gchar *path = resource_path("resources/BITMAP/BITMAP_449.png");
  GtkWidget *main_title_img = gtk_image_new_from_file(path);
  gtk_fixed_put(GTK_FIXED(fixed), main_title_img, 0, 0);

  g_free(path);

  GtkWidget *toolbar = gtk_toolbar_new();
  gtk_widget_set_size_request(toolbar, 800, 40);

  GtkToolItem *tool_item = gtk_tool_button_new(NULL, "Tool");
  gtk_toolbar_insert(GTK_TOOLBAR(toolbar), tool_item, -1);
  g_signal_connect(tool_item, "clicked", G_CALLBACK(on_new_clicked),
                   (gpointer) "Tool");

  gtk_fixed_put(GTK_FIXED(fixed), toolbar, 0, 560);

  g_signal_connect(window, "destroy", G_CALLBACK(gtk_main_quit), NULL);
}
