#ifndef NBFC_TRAY_FAN_POPUP_H_
#define NBFC_TRAY_FAN_POPUP_H_

#include <gtk/gtk.h>

GtkWidget* NBFC_Tray_TogglePopup(GtkStatusIcon* icon);
GtkWidget* NBFC_Tray_TogglePopupAt(gint x, gint y);

#endif