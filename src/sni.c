#include "config.h"

#include <gio/gio.h>
#include <gtk/gtk.h>
#include <string.h>

#include "fan_popup.h"
#include "log.h"
#include "sni.h"

#define SNI_WATCHER_NAME "org.kde.StatusNotifierWatcher"
#define SNI_WATCHER_PATH "/StatusNotifierWatcher"
#define SNI_WATCHER_INTERFACE "org.kde.StatusNotifierWatcher"
#define SNI_ITEM_PATH "/StatusNotifierItem"

static GDBusConnection* NBFC_Tray_SniConnection;

/* libayatana-appindicator 0.5.94 exports neither Activate nor ItemIsMenu,
 * so Plasma routes the left click to a method that does not exist (KDE bug
 * 365308). Exporting org.kde.StatusNotifierItem here keeps the click chain
 * inside this program, the same way nm-applet talks SNI via appindicator. */
static const char* NBFC_Tray_SniIntrospection =
  "<node><interface name='org.kde.StatusNotifierItem'>"
  "<method name='Activate'>"
  "<arg name='x' type='i' direction='in'/><arg name='y' type='i' direction='in'/>"
  "</method>"
  "<method name='SecondaryActivate'>"
  "<arg name='x' type='i' direction='in'/><arg name='y' type='i' direction='in'/>"
  "</method>"
  "<method name='ContextMenu'>"
  "<arg name='x' type='i' direction='in'/><arg name='y' type='i' direction='in'/>"
  "</method>"
  "<method name='Scroll'>"
  "<arg name='delta' type='i' direction='in'/><arg name='direction' type='s' direction='in'/>"
  "</method>"
  "<property name='Category' type='s' access='read'/>"
  "<property name='Id' type='s' access='read'/>"
  "<property name='Title' type='s' access='read'/>"
  "<property name='Status' type='s' access='read'/>"
  "<property name='IconName' type='s' access='read'/>"
  "<property name='IconPixmap' type='a(iiay)' access='read'/>"
  "<property name='ItemIsMenu' type='b' access='read'/>"
  "<property name='Menu' type='s' access='read'/>"
  "</interface></node>";

GdkPixbuf* NBFC_Tray_LoadTrayIcon(gint width, gint height) {
  GBytes* data = g_resources_lookup_data("/org/nbfc-linux/nbfc-tray/tray.png", G_RESOURCE_LOOKUP_FLAGS_NONE, NULL);
  if (!data) return NULL;
  GInputStream* stream = g_memory_input_stream_new_from_data(g_bytes_get_data(data, NULL), g_bytes_get_size(data), NULL);
  GdkPixbuf* pixbuf = gdk_pixbuf_new_from_stream_at_scale(stream, width, height, TRUE, NULL, NULL);
  g_object_unref(stream);
  g_bytes_unref(data);
  return pixbuf;
}

/* Embedded tray.png -> raw ARGB32 pixels for IconPixmap. The SNI spec carries
 * raw pixels, not PNG (hosts read these bytes directly, e.g. Plasma's
 * QImage::Format_ARGB32). GdkPixbuf stores [R,G,B,A]; a native little-endian
 * host decoding 0xAARRGGBB wants [B,G,R,A], hence the R/B swap. Several sizes
 * are offered so the host can pick one matching its icon size: downscaling a
 * larger source stays sharp, upscaling a 16px source does not. */
static GVariant* NBFC_Tray_SniIconPixmap(void) {
  static const gint sizes[] = { 16, 24, 32, 48, 64 };
  GVariantBuilder pixmap;
  g_variant_builder_init(&pixmap, G_VARIANT_TYPE("a(iiay)"));
  gboolean any = FALSE;

  for (guint i = 0; i < G_N_ELEMENTS(sizes); i++) {
    gint width = sizes[i], height = sizes[i];
    GdkPixbuf* pixbuf = NBFC_Tray_LoadTrayIcon(width, height);
    if (!pixbuf)
      continue;

    gint n_channels = gdk_pixbuf_get_n_channels(pixbuf);
    gint rowstride = gdk_pixbuf_get_rowstride(pixbuf);
    const guchar* src = gdk_pixbuf_get_pixels(pixbuf);
    gsize nbytes = (gsize) width * height * 4;
    guchar* dst = g_malloc(nbytes);
    for (gint y = 0; y < height; y++) {
      const guchar* row = src + (gsize) y * rowstride;
      for (gint x = 0; x < width; x++) {
        const guchar* px = row + (gsize) x * n_channels;
        guchar* out = dst + ((gsize) y * width + x) * 4;
        out[0] = px[2];
        out[1] = px[1];
        out[2] = px[0];
        out[3] = (n_channels == 4) ? px[3] : 255;
      }
    }
    g_object_unref(pixbuf);

    GVariant* bytes = g_variant_new_fixed_array(G_VARIANT_TYPE("y"), dst, nbytes, 1);
    g_free(dst);

    GVariantBuilder image;
    g_variant_builder_init(&image, G_VARIANT_TYPE("(iiay)"));
    g_variant_builder_add(&image, "i", width);
    g_variant_builder_add(&image, "i", height);
    g_variant_builder_add_value(&image, bytes);
    g_variant_builder_add_value(&pixmap, g_variant_builder_end(&image));
    any = TRUE;
  }

  if (!any)
    return NULL;
  return g_variant_builder_end(&pixmap);
}

static void NBFC_Tray_SniMethodCall(GDBusConnection* connection, const gchar* sender,
                                     const gchar* path, const gchar* interface,
                                     const gchar* method, GVariant* params,
                                    GDBusMethodInvocation* invocation, gpointer _data) {
  if (!strcmp(method, "Activate") || !strcmp(method, "SecondaryActivate") ||
      !strcmp(method, "ContextMenu")) {
    // The spec delivers the click position in screen coordinates as a hint
    // where to show windows; use it to anchor the popup near the tray icon.
    gint x = 0, y = 0;
    if (params && g_variant_is_of_type(params, G_VARIANT_TYPE("(ii)")))
      g_variant_get(params, "(ii)", &x, &y);
    NBFC_Tray_TogglePopupAt(x, y);
  }
  g_dbus_method_invocation_return_value(invocation, NULL);
}

static GVariant* NBFC_Tray_SniGetProperty(GDBusConnection* connection, const gchar* sender,
                                          const gchar* path, const gchar* interface,
                                          const gchar* property, GError** error, gpointer _data) {
  if (!strcmp(property, "Category"))
    return g_variant_new_string("Application");
  if (!strcmp(property, "Id"))
    return g_variant_new_string("nbfc-tray");
  if (!strcmp(property, "Title"))
    return g_variant_new_string("nbfc-tray");
  if (!strcmp(property, "Status"))
    return g_variant_new_string("Active");
  if (!strcmp(property, "IconName"))
    return g_variant_new_string("");
  if (!strcmp(property, "Menu"))
    return g_variant_new_string("");
  if (!strcmp(property, "ItemIsMenu"))
    return g_variant_new_boolean(FALSE);
  if (!strcmp(property, "IconPixmap")) {
    GVariant* pixmap = NBFC_Tray_SniIconPixmap();
    if (!pixmap) {
      g_set_error(error, G_DBUS_ERROR, G_DBUS_ERROR_FAILED, "Tray icon is unavailable");
      return NULL;
    }
    return pixmap;
  }
  g_set_error(error, G_DBUS_ERROR, G_DBUS_ERROR_UNKNOWN_PROPERTY, "Unknown property: %s", property);
  return NULL;
}

static void NBFC_Tray_SniRegister(void);

static void NBFC_Tray_SniRegisterFinished(GObject* source, GAsyncResult* result, gpointer _data) {
  GError* error = NULL;
  GVariant* reply = g_dbus_connection_call_finish(G_DBUS_CONNECTION(source), result, &error);
  if (error) {
    WARN("StatusNotifierWatcher registration failed: %s", error->message);
    g_error_free(error);
  }
  if (reply)
    g_variant_unref(reply);
}

static void NBFC_Tray_SniRegister(void) {
  g_dbus_connection_call(NBFC_Tray_SniConnection, SNI_WATCHER_NAME, SNI_WATCHER_PATH,
                         SNI_WATCHER_INTERFACE, "RegisterStatusNotifierItem",
                         g_variant_new("(s)", SNI_ITEM_PATH),
                         NULL, G_DBUS_CALL_FLAGS_NONE, -1, NULL,
                         NBFC_Tray_SniRegisterFinished, NULL);
}

static void NBFC_Tray_SniNameOwnerChanged(GDBusConnection* connection, const gchar* sender,
                                           const gchar* object_path, const gchar* interface_name,
                                           const gchar* signal_name, GVariant* parameters,
                                           gpointer _data) {
  const gchar* name, *old_owner, *new_owner;
  g_variant_get(parameters, "(&s&s&s)", &name, &old_owner, &new_owner);
  if (!strcmp(name, SNI_WATCHER_NAME) && new_owner[0] != '\0')
    NBFC_Tray_SniRegister();
}

gboolean NBFC_Tray_SniSetup(void) {
  GError* error = NULL;
  NBFC_Tray_SniConnection = g_bus_get_sync(G_BUS_TYPE_SESSION, NULL, &error);
  if (!NBFC_Tray_SniConnection) {
    WARN("Failed to connect to the session bus: %s", error ? error->message : "unknown");
    if (error)
      g_error_free(error);
    return FALSE;
  }

  GDBusNodeInfo* node = g_dbus_node_info_new_for_xml(NBFC_Tray_SniIntrospection, &error);
  if (!node) {
    WARN("Failed to parse SNI introspection: %s", error ? error->message : "unknown");
    if (error)
      g_error_free(error);
    return FALSE;
  }

  GDBusInterfaceVTable vtable = {
    NBFC_Tray_SniMethodCall,
    NBFC_Tray_SniGetProperty,
    NULL,
  };
  guint id = g_dbus_connection_register_object(NBFC_Tray_SniConnection, SNI_ITEM_PATH,
                                               node->interfaces[0], &vtable, NULL, NULL, &error);
  g_dbus_node_info_unref(node);
  if (id == 0) {
    WARN("Failed to register %s: %s", SNI_ITEM_PATH, error ? error->message : "unknown");
    if (error)
      g_error_free(error);
    return FALSE;
  }

  g_dbus_connection_signal_subscribe(NBFC_Tray_SniConnection, "org.freedesktop.DBus",
                                      "org.freedesktop.DBus", "NameOwnerChanged",
                                      "/org/freedesktop/DBus", NULL, G_DBUS_SIGNAL_FLAGS_NONE,
                                      NBFC_Tray_SniNameOwnerChanged, NULL, NULL);

  NBFC_Tray_SniRegister();
  return TRUE;
}
