#include "config.h"

#include <gtk/gtk.h>
#include <stdio.h>
#include <string.h>

#include "fan_popup.h"
#include "log.h"

#define NBFC_TRAY_ICON_FILE DATA_DIR "/tray.ico"

static GtkStatusIcon* NBFC_Tray_StatusIcon;

static GdkPixbuf* NBFC_Tray_LoadPixbuf(const char* path) {
  GError* error = NULL;
  gint width, height;

  gtk_icon_size_lookup(GTK_ICON_SIZE_BUTTON, &width, &height);

  GdkPixbuf* pixbuf = gdk_pixbuf_new_from_file_at_size(path, width, height, &error);
  if (! pixbuf)
    WARN("Failed to load icon %s: %s", path, error ? error->message : "unknown error");

  if (error)
    g_error_free(error);

  return pixbuf;
}

static void NBFC_Tray_StatusIconActivate(GtkStatusIcon* icon, gpointer _data) {
  NBFC_Tray_TogglePopup(icon);
}

static void NBFC_Tray_StatusIconPopup(GtkStatusIcon* icon, guint button, guint activate_time, gpointer _data) {
  NBFC_Tray_TogglePopup(icon);
}

int main(int argc, char* argv[]) {
  if (argc > 1 && (! strcmp(argv[1], "--version") || ! strcmp(argv[1], "-v"))) {
    printf("nbfc-tray %s\n", VERSION);
    return 0;
  }

  if (argc > 1 && (! strcmp(argv[1], "--help") || ! strcmp(argv[1], "-h"))) {
    printf("Usage: nbfc-tray\n");
    return 0;
  }

  gtk_init(&argc, &argv);

  NBFC_Tray_StatusIcon = gtk_status_icon_new();
  g_signal_connect(NBFC_Tray_StatusIcon, "activate", G_CALLBACK(NBFC_Tray_StatusIconActivate), NULL);
  g_signal_connect(NBFC_Tray_StatusIcon, "popup-menu", G_CALLBACK(NBFC_Tray_StatusIconPopup), NULL);

  GdkPixbuf* pixbuf = NBFC_Tray_LoadPixbuf(NBFC_TRAY_ICON_FILE);
  if (pixbuf) {
    gtk_status_icon_set_from_pixbuf(NBFC_Tray_StatusIcon, pixbuf);
    g_object_unref(pixbuf);
  } else {
    gtk_status_icon_set_from_icon_name(NBFC_Tray_StatusIcon, "computer");
  }

  gtk_main();

  return 0;
}