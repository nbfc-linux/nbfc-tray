#include "config.h"

#include <gtk/gtk.h>
#include <stdio.h>
#include <string.h>

#ifdef GDK_WINDOWING_X11
#include <gdk/gdkx.h>
#endif

#include "fan_popup.h"
#include "log.h"
#include "sni.h"

static GtkStatusIcon* NBFC_Tray_StatusIcon;

static void NBFC_Tray_StatusIconActivate(GtkStatusIcon* icon, gpointer _data) {
  NBFC_Tray_TogglePopup(icon);
}

static void NBFC_Tray_StatusIconPopup(GtkStatusIcon* icon, guint button, guint activate_time, gpointer _data) {
  NBFC_Tray_TogglePopup(icon);
}

int main(int argc, char* argv[]) {
  gboolean force_indicator = FALSE;
  if (argc > 1) {
    if (!strcmp(argv[1], "--version") || !strcmp(argv[1], "-v")) {
      printf("nbfc-tray %s\n", VERSION);
      return 0;
    }
    if (!strcmp(argv[1], "--help") || !strcmp(argv[1], "-h")) {
      printf("Usage: nbfc-tray [--indicator] [--version] [--help]\n"
             "  --indicator  Use the StatusNotifierItem/D-Bus tray instead of GtkStatusIcon\n"
             "  --version    Show version information and exit\n"
             "  --help       Show this help message and exit\n");
      return 0;
    }
    if (!strcmp(argv[1], "--indicator"))
      force_indicator = TRUE;
    else {
      fprintf(stderr, "Unknown option: %s\n", argv[1]);
      return 1;
    }
  }

  gtk_init(&argc, &argv);

  /* StatusNotifierItem is what the Plasma systray speaks natively; on X11 the
   * classic XEmbed GtkStatusIcon still works and stays the default. */
  gboolean use_sni = force_indicator;
#ifdef GDK_WINDOWING_X11
  if (!use_sni && !GDK_IS_X11_DISPLAY(gdk_display_get_default()))
    use_sni = TRUE;
#else
  use_sni = TRUE;
#endif

  gboolean tray_ready = FALSE;
  if (use_sni)
    tray_ready = NBFC_Tray_SniSetup();

  if (!tray_ready) {
    GdkPixbuf* pixbuf = NBFC_Tray_LoadTrayIcon(64, 64);
    NBFC_Tray_StatusIcon = gtk_status_icon_new_from_pixbuf(pixbuf);
    if (pixbuf)
      g_object_unref(pixbuf);
    if (!NBFC_Tray_StatusIcon) {
      WARN("Failed to create status icon");
      return 1;
    }
    gtk_status_icon_set_title(NBFC_Tray_StatusIcon, "nbfc-tray");
    g_signal_connect(NBFC_Tray_StatusIcon, "activate", G_CALLBACK(NBFC_Tray_StatusIconActivate), NULL);
    g_signal_connect(NBFC_Tray_StatusIcon, "popup-menu", G_CALLBACK(NBFC_Tray_StatusIconPopup), NULL);
  }

  INFO("Tray backend: %s\n", tray_ready ? "SNI" : "XEmbed");
  fprintf(stderr, "nbfc-tray: Tray backend: %s\n", tray_ready ? "SNI" : "XEmbed");

  gtk_main();
  return 0;
}
