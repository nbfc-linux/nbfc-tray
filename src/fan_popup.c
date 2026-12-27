#include "fan_popup.h"

#include <stdbool.h>
#include <stdint.h>
#include <gtk/gtk.h>
#include <stdio.h>
#include <string.h>

#include "log.h"
#include "nbfc.h"

#define NBFC_TRAY_MAX_FANS 256

struct FanData {
  GtkScale*        slider;
  GtkToggleButton* toggle;
};

static GtkWidget*     NBFC_Tray_Popup;
static struct FanData NBFC_Tray_Fans[NBFC_TRAY_MAX_FANS];
static bool           NBFC_Tray_ToggleSuppressed;

static void Fan_SliderChanged(GtkRange* range, gpointer user_data) {
  const int   fan = (int) (uintptr_t) user_data;
  const float val = gtk_range_get_value(range);

  NBFC_SetFanSpeed(fan, val, false, NULL);

  // Deactivating "Auto" emits "toggled", which would re-send the same speed
  // via Fan_ToggleChanged. Suppress: the slider change is the only request.
  NBFC_Tray_ToggleSuppressed = true;
  gtk_toggle_button_set_active(NBFC_Tray_Fans[fan].toggle, false);
  NBFC_Tray_ToggleSuppressed = false;
}

static void Fan_ToggleChanged(GtkToggleButton* button, gpointer user_data) {
  if (NBFC_Tray_ToggleSuppressed)
    return;

  const int   fan    = (int) (uintptr_t) user_data;
  const bool  active = gtk_toggle_button_get_active(button);
  const float speed  = active ? -1.0f :
    gtk_range_get_value(GTK_RANGE(NBFC_Tray_Fans[fan].slider));

  NBFC_SetFanSpeed(fan, speed, false, NULL);
}

static GtkWidget* Fan_CreateControls(int fan_index, float speed, bool auto_mode) {
  GtkWidget* box;
  GtkWidget* slider;
  GtkWidget* check;
  const gpointer user_data = (gpointer) (uintptr_t) fan_index;

  box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);

  slider = gtk_scale_new_with_range(GTK_ORIENTATION_VERTICAL, 0, 100, 1);
  gtk_range_set_value(GTK_RANGE(slider), speed);
  gtk_scale_set_draw_value(GTK_SCALE(slider), TRUE);
  gtk_scale_set_value_pos(GTK_SCALE(slider), GTK_POS_TOP);
  gtk_widget_set_size_request(slider, 80, 200);

  check = gtk_check_button_new_with_label("Auto");
  gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(check), auto_mode);

  gtk_box_pack_start(GTK_BOX(box), slider, FALSE, FALSE, 0);
  gtk_box_pack_start(GTK_BOX(box), check, FALSE, FALSE, 0);

  g_signal_connect(slider, "value-changed", G_CALLBACK(Fan_SliderChanged), user_data);
  g_signal_connect(check, "toggled", G_CALLBACK(Fan_ToggleChanged), user_data);

  NBFC_Tray_Fans[fan_index].slider = GTK_SCALE(slider);
  NBFC_Tray_Fans[fan_index].toggle = GTK_TOGGLE_BUTTON(check);

  return box;
}

static GtkWidget* NBFC_Tray_CreatePopup(void) {
  GtkWidget* box;
  GtkWidget* window = NULL;
  struct NBFC_ServiceInfo info;
  struct NBFC_Error error;

  if (NBFC_GetServiceStatus(&info, &error) != 0)
    return NULL;

  window = gtk_window_new(GTK_WINDOW_TOPLEVEL);
  gtk_window_set_type_hint(GTK_WINDOW(window), GDK_WINDOW_TYPE_HINT_UTILITY);
  gtk_window_set_decorated(GTK_WINDOW(window), FALSE);
  gtk_window_set_resizable(GTK_WINDOW(window), FALSE);
  gtk_window_set_skip_taskbar_hint(GTK_WINDOW(window), TRUE);
  gtk_window_set_skip_pager_hint(GTK_WINDOW(window), TRUE);
  gtk_window_set_keep_above(GTK_WINDOW(window), TRUE);
  gtk_window_stick(GTK_WINDOW(window));

  box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 12);
  gtk_container_set_border_width(GTK_CONTAINER(box), 10);

  int fan_index = 0;
  for (int i = 0; i < info.fan_count; i++) {
    if (fan_index >= NBFC_TRAY_MAX_FANS) {
      WARN("Daemon reports more than %d fans; ignoring the rest", NBFC_TRAY_MAX_FANS);
      break;
    }

    gtk_box_pack_start(
        GTK_BOX(box),
        Fan_CreateControls(
            fan_index,
            (float) info.fans[i].requested_speed,
            info.fans[i].auto_mode
        ),
        FALSE, FALSE, 0
    );

    ++fan_index;
  }

  gtk_container_add(GTK_CONTAINER(window), box);

  NBFC_FreeServiceStatus(&info);
  return window;
}

static gboolean NBFC_Tray_PopupFocusOut(GtkWidget* widget, GdkEventFocus* event, gpointer _data) {
  if (NBFC_Tray_Popup != NULL) {
    gtk_widget_destroy(NBFC_Tray_Popup);
    NBFC_Tray_Popup = NULL;
  }

  return FALSE;
}

static void NBFC_Tray_PopupDestroyed(GtkWidget* widget, gpointer _data) {
  NBFC_Tray_Popup = NULL;
}

GtkWidget* NBFC_Tray_TogglePopup(GtkStatusIcon* icon) {
  if (NBFC_Tray_Popup != NULL) {
    gtk_widget_destroy(NBFC_Tray_Popup);
    NBFC_Tray_Popup = NULL;
    return NULL;
  }

  NBFC_Tray_Popup = NBFC_Tray_CreatePopup();
  if (! NBFC_Tray_Popup)
    return NULL;

  g_signal_connect(NBFC_Tray_Popup, "focus-out-event", G_CALLBACK(NBFC_Tray_PopupFocusOut), NULL);
  g_signal_connect(NBFC_Tray_Popup, "destroy", G_CALLBACK(NBFC_Tray_PopupDestroyed), NULL);

  if (icon) {
    GdkScreen* screen = NULL;
    GtkOrientation orientation;
    GdkRectangle rect;

    if (gtk_status_icon_get_geometry(icon, &screen, &rect, &orientation)) {
      const gint screen_height = gdk_screen_get_height(screen);
      const gint popup_height = 240;
      gint y = rect.y + rect.height;

      if (y + popup_height > screen_height)
        y = rect.y - popup_height;
      if (y < 0)
        y = 0;

      gtk_window_move(GTK_WINDOW(NBFC_Tray_Popup), rect.x, y);
    }
  }

  gtk_widget_show_all(NBFC_Tray_Popup);
  gtk_widget_grab_focus(NBFC_Tray_Popup);

  return NBFC_Tray_Popup;
}