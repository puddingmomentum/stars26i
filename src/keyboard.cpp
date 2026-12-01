#include "keyboard.h"

gboolean on_key_press(GtkWidget *widget, GdkEventKey *event, gpointer data) {
  switch (event->keyval) {
  case GDK_KEY_period:

    break;
  case GDK_KEY_comma:

    break;
  case GDK_KEY_Escape:
    break;
  }

  return TRUE;
}
