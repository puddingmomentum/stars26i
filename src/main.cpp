// Copyright 2026 Rob O'Dwyer

#include "include/arena.h"
#include "include/helper.h"
#include "include/keyboard.h"
#include "include/title.h"
#include <gtk/gtk.h>

typedef struct {
  uint32_t seed;
  Arena stack_arena;
} GlobalState;

GlobalState g_State = {0};

int main(int argc, char *argv[]) {
  gchar *path = resource_path("resources/BITMAP/BITMAP_449.png");
  if (!g_file_test(path, G_FILE_TEST_EXISTS)) {
    g_print("CRITICAL ERROR: resources/BITMAP/BITMAP_449.png not found at %s\n",
            g_get_current_dir());
  } else {
    g_print("SUCCESS: Resource file located.\n");
  }

  g_free(path);

  gtk_init(&argc, &argv);

  uint32_t seed = (uint32_t)g_get_monotonic_time() / 1000;

  GtkWidget *window = gtk_window_new(GTK_WINDOW_TOPLEVEL);
  create_main_window_800x600(window);

  gtk_widget_show_all(window);
  gtk_main();

  return 0;
}
