#include "title.h"
#include "gamestate.h"
#include "helper.h"

#include <glib-object.h>
#include <glib.h>
#include <cstring>
#include <gtk/gtk.h>
#include <string>

namespace {

std::string g_last_game_path;

void show_info_dialog(GtkWidget *parent, const char *title,
                      const char *message) {
  GtkWindow *win = parent ? GTK_WINDOW(gtk_widget_get_toplevel(parent)) : NULL;
  GtkWidget *dialog = gtk_message_dialog_new(
      win, GTK_DIALOG_MODAL, GTK_MESSAGE_INFO, GTK_BUTTONS_OK, "%s", message);
  gtk_window_set_title(GTK_WINDOW(dialog), title);
  gtk_dialog_run(GTK_DIALOG(dialog));
  gtk_widget_destroy(dialog);
}

void add_file_filter(GtkFileChooser *chooser, const char *name,
                     const char *const *patterns) {
  GtkFileFilter *filter = gtk_file_filter_new();
  gtk_file_filter_set_name(filter, name);
  for (int i = 0; patterns[i] != NULL; ++i) {
    gtk_file_filter_add_pattern(filter, patterns[i]);
  }
  gtk_file_chooser_add_filter(chooser, filter);
}

void apply_title_button_css(GtkWidget *button) {
  static GtkCssProvider *provider = NULL;
  if (!provider) {
    provider = gtk_css_provider_new();
    const char *css = "button.stars-title-btn {"
                      "  min-width: 120px;"
                      "  min-height: 32px;"
                      "  padding: 6px 14px;"
                      "  font-weight: bold;"
                      "  color: #f0e6c8;"
                      "  background-image: none;"
                      "  background-color: rgba(20, 24, 38, 0.88);"
                      "  border: 1px solid #8a7340;"
                      "  border-radius: 4px;"
                      "}"
                      "button.stars-title-btn:hover {"
                      "  background-color: rgba(42, 52, 82, 0.95);"
                      "  border-color: #d4af37;"
                      "}"
                      "button.stars-title-btn:active {"
                      "  background-color: rgba(15, 18, 28, 0.95);"
                      "}";
    gtk_css_provider_load_from_data(provider, css, -1, NULL);
  }

  GtkStyleContext *ctx = gtk_widget_get_style_context(button);
  gtk_style_context_add_class(ctx, "stars-title-btn");
  gtk_style_context_add_provider(ctx, GTK_STYLE_PROVIDER(provider),
                                 GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
}

GtkWidget *create_title_button(const char *label, GCallback callback,
                               gpointer user_data) {
  GtkWidget *btn = gtk_button_new_with_label(label);
  apply_title_button_css(btn);
  g_signal_connect(btn, "clicked", callback, user_data);
  return btn;
}

} // namespace

void set_background_pattern(GtkWidget *widget) {
  auto path = resource_path("resources/BITMAP/BITMAP_SCREEN50BMP.png");
  gchar *uri =
      g_filename_to_uri(path.c_str(), NULL,
                        NULL); // file:///...., handles spaces and Windows paths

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

  g_object_unref(provider);
  g_free(css);
  g_free(uri);
}

void on_new_clicked(GtkWidget *widget, gpointer data) {
  (void)data;
  show_info_dialog(
      widget, "New Game",
      "New Game / Race Wizard is not yet implemented.\n\n"
      "Use \"Load Game...\" to open an existing Stars! save file.");
}

void on_continue_clicked(GtkWidget *widget, gpointer data) {
  (void)data;
  if (g_last_game_path.empty()) {
    show_info_dialog(widget, "Continue Game",
                     "No recent game found.\n\n"
                     "Use \"Load Game...\" to open a .M* file.");
    return;
  }

  gchar *msg = g_strdup_printf("Ready to continue:\n%s\n\n"
                               "(Galaxy map view not yet implemented.)",
                               g_last_game_path.c_str());
  show_info_dialog(widget, "Continue Game", msg);
  g_free(msg);
}

void on_load_clicked(GtkWidget *widget, gpointer data) {
  (void)data;
  GtkWindow *parent = GTK_WINDOW(gtk_widget_get_toplevel(widget));
  GtkWidget *dialog = gtk_file_chooser_dialog_new(
      "Open Stars! Game File", parent, GTK_FILE_CHOOSER_ACTION_OPEN, "_Cancel",
      GTK_RESPONSE_CANCEL, "_Open", GTK_RESPONSE_ACCEPT, NULL);

  const char *stars_patterns[] = {"*.m[0-9]*", "*.M[0-9]*", NULL};
  const char *all_patterns[] = {"*", NULL};
  add_file_filter(GTK_FILE_CHOOSER(dialog), "Stars! Game Files (*.m*)",
                  stars_patterns);
  add_file_filter(GTK_FILE_CHOOSER(dialog), "All Files (*)", all_patterns);

  if (!g_last_game_path.empty()) {
    gchar *dir = g_path_get_dirname(g_last_game_path.c_str());
    gtk_file_chooser_set_current_folder(GTK_FILE_CHOOSER(dialog), dir);
    g_free(dir);
  }

  char *filename = NULL;
  if (gtk_dialog_run(GTK_DIALOG(dialog)) == GTK_RESPONSE_ACCEPT) {
    filename = gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(dialog));
  }
  gtk_widget_destroy(dialog);
  if (!filename)
    return;

  int err = stars::load_game(filename);
  if (!err) {
    g_last_game_path = filename;
    g_print("Selected Stars! file: %s\n", filename);
    show_info_dialog(widget, "Game Loaded", filename);
  } else {
    gchar *m = g_strdup_printf("%s (code: %d)", load_error_text(err), err);
    show_info_dialog(widget, "Load Failed", m);
    g_free(m);
  }

  g_free(filename);
}

void on_exit_clicked(GtkWidget *widget, gpointer data) {
  (void)data;
  GtkWidget *current_window = gtk_widget_get_toplevel(widget);
  gtk_widget_destroy(current_window);
}

void create_main_window_800x600(GtkWidget *window) {
  gtk_window_set_title(GTK_WINDOW(window), "Stars! 2.6i");
  gtk_window_set_default_size(GTK_WINDOW(window), 800, 600);
  gtk_window_set_resizable(GTK_WINDOW(window), FALSE);
  gtk_window_set_position(GTK_WINDOW(window), GTK_WIN_POS_CENTER);

  auto icon_path = resource_path("resources/ICON/ICON_STARSICO.ico");
  gtk_window_set_icon_from_file(GTK_WINDOW(window), icon_path.c_str(), NULL);

  GtkWidget *overlay = gtk_overlay_new();
  gtk_container_add(GTK_CONTAINER(window), overlay);
  gtk_widget_set_size_request(overlay, 800, 600);
  set_background_pattern(overlay);

  GtkWidget *fixed = gtk_fixed_new();
  gtk_widget_set_size_request(fixed, 800, 600);
  gtk_container_add(GTK_CONTAINER(overlay), fixed);

  auto path = resource_path("resources/BITMAP/BITMAP_449.png");
  GtkWidget *main_title_img = gtk_image_new_from_file(path.c_str());
  gtk_fixed_put(GTK_FIXED(fixed), main_title_img, 0, 0);

  GtkWidget *button_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 16);
  gtk_widget_set_halign(button_box, GTK_ALIGN_CENTER);
  gtk_widget_set_valign(button_box, GTK_ALIGN_END);
  gtk_widget_set_margin_bottom(button_box, 24);

  gtk_box_pack_start(
      GTK_BOX(button_box),
      create_title_button("New Game", G_CALLBACK(on_new_clicked), NULL), FALSE,
      FALSE, 0);
  gtk_box_pack_start(
      GTK_BOX(button_box),
      create_title_button("Continue", G_CALLBACK(on_continue_clicked), NULL),
      FALSE, FALSE, 0);
  gtk_box_pack_start(
      GTK_BOX(button_box),
      create_title_button("Load Game...", G_CALLBACK(on_load_clicked), NULL),
      FALSE, FALSE, 0);
  gtk_box_pack_start(
      GTK_BOX(button_box),
      create_title_button("Exit", G_CALLBACK(on_exit_clicked), NULL), FALSE,
      FALSE, 0);

  gtk_overlay_add_overlay(GTK_OVERLAY(overlay), button_box);

  g_signal_connect(window, "destroy", G_CALLBACK(gtk_main_quit), NULL);
}

const char *load_error_text(int err) {
  switch (err) {
  case 30:
    return "The .XY file isn't a universe file.";
  case 31:
    return "Pick a player turn file (.M1, .M2, ...).";
  case 32:
    return "The .M and .XY files are from different games.";
  }
  const char *which = err >= 20 ? "universe (.XY)" : "turn (.M)";
  static char buf[128];
  const char *why;
  switch (err % 10) {
  case 1:
    why = "couldn't be opened";
    break;
  case 2:
    why = "is truncated";
    break;
  case 3:
    why = "has extra data at the end";
    break;
  case 4:
    why = "isn't a Stars! file";
    break;
  case 5:
    why = "is from an unsupported Stars! version";
    break;
  default:
    why = "failed to load";
  }
  g_snprintf(buf, sizeof buf, "The %s file %s.", which, why);
  return buf;
}
