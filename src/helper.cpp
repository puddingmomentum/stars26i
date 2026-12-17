#include "helper.h"

std::string resource_path(const gchar *rel) {
  gchar *exe_dir = NULL;

#ifdef _WIN32
  exe_dir = g_win32_get_package_installation_directory_of_module(NULL);
#else
  gchar *exe = g_file_read_link("/proc/self/exe", NULL);
  if (exe) {
    exe_dir = g_path_get_dirname(exe);
    g_free(exe);
  }
#endif
  if (!exe_dir)
    exe_dir = g_get_current_dir(); // fallback if exe dir not found
  gchar *path = g_build_filename(exe_dir, rel, NULL);
  g_free(exe_dir);

  std::string result = path ? path : "";
  g_free(path);

  return result;
}
