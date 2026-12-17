// Copyright 2026 Rob O'Dwyer

#include "main.h"
#include "arena.h"
#include "byte_reader.h"
#include "helper.h"
#include "title.h"
#include <gtk/gtk.h>
#include <iostream>

std::unique_ptr<Arena> stack_arena;

int main(int argc, char *argv[]) {
  test();
  // stack_arena = ArenaAlloc(4 * 1024 * 1024);
  // std::string path = resource_path("resources/BITMAP/BITMAP_449.png");
  // if (!g_file_test(path.c_str(), G_FILE_TEST_EXISTS)) {
  //   g_print("CRITICAL ERROR: resources/BITMAP/BITMAP_449.png not found at
  //   %s\n",
  //           path.c_str());
  // } else {
  //   g_print("SUCCESS: Resource file located.\n");
  // }
  //
  // gtk_init(&argc, &argv);
  //
  // uint32_t seed = (uint32_t)g_get_monotonic_time() / 1000;
  //
  // GtkWidget *window = gtk_window_new(GTK_WINDOW_TOPLEVEL);
  // create_main_window_800x600(window);
  //
  // gtk_widget_show_all(window);
  // gtk_main();

  return 0;
}

void test() {
  std::vector<uint8_t> golem = {0x04, 0xb6, 0x75, 0x2d, 0xbf};
  auto br = stars::ByteReader(golem);
  std::cout << br.stars_string() << std::endl;
}
