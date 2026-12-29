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

// The scale range is integral (0..100, step 1), but GtkAdjustment stores a
// double: a fractional daemon RequestedSpeed survives gtk_range_set_value(),
// and every drag tick must keep flowing to the daemon. Round and clamp so the
// value handed to NBFC_SetFanSpeed() is always an integer percentage 0..100.
// The -1.0f auto sentinel never passes through here.
static float Fan_IntegerSpeed(float speed) {
  if (!(speed >= 0.0f))  // also catches NaN
    return 0.0f;
  if (speed > 100.0f)
    return 100.0f;
  return (float) ((int) (speed + 0.5f));
}

static void Fan_CapUtf8(char* s, gsize max_chars) {
  char* p = s;
  gsize count = 0;
  while (*p != '\0' && count < max_chars) {
    ++p;
    while (((unsigned char) *p & 0xC0) == 0x80)
      ++p;
    ++count;
  }
  *p = '\0';
}

static void Fan_SliderChanged(GtkRange* range, gpointer user_data) {
  const int   fan = (int) (uintptr_t) user_data;
  const float val = Fan_IntegerSpeed(gtk_range_get_value(range));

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
    Fan_IntegerSpeed(gtk_range_get_value(GTK_RANGE(NBFC_Tray_Fans[fan].slider)));

  NBFC_SetFanSpeed(fan, speed, false, NULL);
}

static GtkWidget* Fan_CreateControls(int fan_index, const struct NBFC_FanInfo* fan) {
  GtkWidget* box;
  GtkWidget* name_label;
  GtkWidget* value_label;
  GtkWidget* slider;
  GtkWidget* check;
  const gpointer user_data = (gpointer) (uintptr_t) fan_index;
  char text[128];

  box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);

  snprintf(text, sizeof(text), "#%d %s", fan_index, fan->name ? fan->name : "");
  Fan_CapUtf8(text, 20);
  name_label = gtk_label_new(text);

  snprintf(text, sizeof(text), "%d%% / %.2f °C",
      (int) Fan_IntegerSpeed((float) fan->current_speed), fan->temperature);
  value_label = gtk_label_new(text);

  slider = gtk_scale_new_with_range(GTK_ORIENTATION_VERTICAL, 0, 100, 1);
  // Daemon status may report a fractional/out-of-range RequestedSpeed; keep
  // the slider on integral values (see Fan_IntegerSpeed).
  gtk_range_set_value(GTK_RANGE(slider), Fan_IntegerSpeed((float) fan->requested_speed));
  gtk_scale_set_draw_value(GTK_SCALE(slider), TRUE);
  gtk_scale_set_value_pos(GTK_SCALE(slider), GTK_POS_TOP);
  gtk_widget_set_size_request(slider, 80, 200);

  check = gtk_check_button_new_with_label("Auto");
  gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(check), fan->auto_mode);

  gtk_box_pack_start(GTK_BOX(box), name_label, FALSE, FALSE, 0);
  gtk_box_pack_start(GTK_BOX(box), value_label, FALSE, FALSE, 0);
  gtk_box_pack_start(GTK_BOX(box), slider, FALSE, FALSE, 0);
  gtk_box_pack_start(GTK_BOX(box), check, FALSE, FALSE, 0);

  g_signal_connect(slider, "value-changed", G_CALLBACK(Fan_SliderChanged), user_data);
  g_signal_connect(check, "toggled", G_CALLBACK(Fan_ToggleChanged), user_data);

  NBFC_Tray_Fans[fan_index].slider = GTK_SCALE(slider);
  NBFC_Tray_Fans[fan_index].toggle = GTK_TOGGLE_BUTTON(check);

  return box;
}

static GtkWidget* NBFC_Tray_CreatePopupWindow(void) {
  GtkWidget* window = gtk_window_new(GTK_WINDOW_TOPLEVEL);
  gtk_window_set_type_hint(GTK_WINDOW(window), GDK_WINDOW_TYPE_HINT_UTILITY);
  gtk_window_set_decorated(GTK_WINDOW(window), FALSE);
  gtk_window_set_resizable(GTK_WINDOW(window), FALSE);
  gtk_window_set_skip_taskbar_hint(GTK_WINDOW(window), TRUE);
  gtk_window_set_skip_pager_hint(GTK_WINDOW(window), TRUE);
  gtk_window_set_keep_above(GTK_WINDOW(window), TRUE);
  gtk_window_stick(GTK_WINDOW(window));
  return window;
}

static GtkWidget* NBFC_Tray_CreateMessagePopup(const char* message) {
  GtkWidget* window = NBFC_Tray_CreatePopupWindow();
  GtkWidget* label = gtk_label_new(message);
  gtk_container_add(GTK_CONTAINER(window), label);
  return window;
}

static GtkWidget* NBFC_Tray_CreatePopup(void) {
  GtkWidget* window;
  GtkWidget* outer;
  GtkWidget* fans_box;
  GtkWidget* notice;
  struct NBFC_ServiceInfo info;
  struct NBFC_Error error;

  if (NBFC_GetServiceStatus(&info, &error) != 0) {
    WARN("Cannot get status: %s", error.message);
    return NBFC_Tray_CreateMessagePopup("NBFC-Linux not running");
  }

  window = NBFC_Tray_CreatePopupWindow();

  outer = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
  gtk_container_set_border_width(GTK_CONTAINER(outer), 10);

  if (info.read_only) {
    notice = gtk_label_new("Service is read-only");
    gtk_box_pack_start(GTK_BOX(outer), notice, FALSE, FALSE, 0);
  }

  fans_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 12);

  int fan_index = 0;
  for (int i = 0; i < info.fan_count; i++) {
    if (fan_index >= NBFC_TRAY_MAX_FANS) {
      WARN("Daemon reports more than %d fans; ignoring the rest", NBFC_TRAY_MAX_FANS);
      break;
    }

    gtk_box_pack_start(
        GTK_BOX(fans_box),
        Fan_CreateControls(fan_index, &info.fans[i]),
        FALSE, FALSE, 0
    );

    ++fan_index;
  }

  gtk_box_pack_start(GTK_BOX(outer), fans_box, TRUE, TRUE, 0);
  gtk_container_add(GTK_CONTAINER(window), outer);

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

static GtkWidget* NBFC_Tray_OpenPopup(void) {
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

  return NBFC_Tray_Popup;
}

GtkWidget* NBFC_Tray_TogglePopup(GtkStatusIcon* icon) {
  GtkWidget* window = NBFC_Tray_OpenPopup();
  if (! window)
    return NULL;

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

      gtk_window_move(GTK_WINDOW(window), rect.x, y);
    }
  }

  gtk_widget_show_all(window);
  gtk_widget_grab_focus(window);

  return NBFC_Tray_Popup;
}

/* The StatusNotifierItem spec passes the click position in screen coordinates
 * with Activate/SecondaryActivate/ContextMenu as a hint where to show windows.
 * Anchor the popup just below that point so it appears near the tray icon
 * instead of at the window manager default position; flip above the anchor
 * when the popup would overflow the bottom of the screen. */
GtkWidget* NBFC_Tray_TogglePopupAt(gint x, gint y) {
  GtkWidget* window = NBFC_Tray_OpenPopup();
  if (! window)
    return NULL;

  GdkScreen* screen = gdk_screen_get_default();
  const gint screen_height = gdk_screen_get_height(screen);
  const gint popup_height = 240;
  gint py = y + 24; /* below the tray icon */

  if (py + popup_height > screen_height)
    py = y - popup_height;
  if (py < 0)
    py = 0;

  gtk_window_move(GTK_WINDOW(window), x, py);
  gtk_widget_show_all(window);
  gtk_widget_grab_focus(window);

  return NBFC_Tray_Popup;
}