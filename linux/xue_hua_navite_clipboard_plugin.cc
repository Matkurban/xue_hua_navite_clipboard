#include "include/xue_hua_navite_clipboard/xue_hua_navite_clipboard_plugin.h"

#include <flutter_linux/flutter_linux.h>
#include <gtk/gtk.h>

#include "clipboard_api.g.h"
#include "handlers/clipboard_metadata_handler.h"
#include "handlers/clipboard_read_handler.h"
#include "handlers/clipboard_write_handler.h"
#include "listener/clipboard_change_tracker.h"
#include "utils/gtk_clipboard_utils.h"
#include "xue_hua_navite_clipboard_plugin_private.h"

#define XUE_HUA_NAVITE_CLIPBOARD_PLUGIN(obj) \
  (G_TYPE_CHECK_INSTANCE_CAST((obj), xue_hua_navite_clipboard_plugin_get_type(), \
                              XueHuaNaviteClipboardPlugin))

struct _XueHuaNaviteClipboardPlugin {
  GObject parent_instance;
  ClipboardClipboardFlutterApi* flutter_api;
  xue_hua_navite_clipboard::ClipboardChangeTracker* change_tracker;
};

G_DEFINE_TYPE(XueHuaNaviteClipboardPlugin, xue_hua_navite_clipboard_plugin,
              g_object_get_type())

static ClipboardClipboardHostApiWriteItemsResponse* on_write_items(
    FlValue* items,
    ClipboardWireClipboardWriteOptions* options,
    gpointer user_data) {
  XueHuaNaviteClipboardPlugin* self =
      XUE_HUA_NAVITE_CLIPBOARD_PLUGIN(user_data);
  return xue_hua_navite_clipboard::handle_write_items(
      items, options, self->change_tracker);
}

static ClipboardClipboardHostApiReadItemsResponse* on_read_items(
    ClipboardWireClipboardReadOptions* options,
    gpointer /*user_data*/) {
  return xue_hua_navite_clipboard::handle_read_items(options);
}

static void on_get_metadata(
    ClipboardWireClipboardBufferTarget* target,
    gboolean detect_patterns,
    ClipboardClipboardHostApiResponseHandle* response_handle,
    gpointer user_data) {
  XueHuaNaviteClipboardPlugin* self =
      XUE_HUA_NAVITE_CLIPBOARD_PLUGIN(user_data);
  xue_hua_navite_clipboard::handle_get_metadata(
      target, detect_patterns, response_handle, self->change_tracker);
}

static ClipboardClipboardHostApiGetChangeCountResponse* on_get_change_count(
    ClipboardWireClipboardBufferTarget* target,
    gpointer user_data) {
  XueHuaNaviteClipboardPlugin* self =
      XUE_HUA_NAVITE_CLIPBOARD_PLUGIN(user_data);
  ClipboardWireClipboardBuffer buffer =
      target ? clipboard_wire_clipboard_buffer_target_get_buffer(target)
             : XUE_HUA_NAVITE_CLIPBOARD_WIRE_CLIPBOARD_BUFFER_GENERAL;
  int64_t count =
      self->change_tracker ? self->change_tracker->GetChangeCount(buffer) : 0;
  return clipboard_clipboard_host_api_get_change_count_response_new(count);
}

static ClipboardClipboardHostApiClearResponse* on_clear(
    ClipboardWireClipboardBufferTarget* target,
    gpointer user_data) {
  XueHuaNaviteClipboardPlugin* self =
      XUE_HUA_NAVITE_CLIPBOARD_PLUGIN(user_data);
  ClipboardWireClipboardBuffer buffer =
      target ? clipboard_wire_clipboard_buffer_target_get_buffer(target)
             : XUE_HUA_NAVITE_CLIPBOARD_WIRE_CLIPBOARD_BUFFER_GENERAL;
  GtkClipboard* cb = xue_hua_navite_clipboard::resolve_gtk_clipboard(buffer);
  gtk_clipboard_clear(cb);
  if (self->change_tracker) {
    self->change_tracker->RecordInternalChange(buffer);
  }
  return clipboard_clipboard_host_api_clear_response_new(TRUE);
}

static ClipboardClipboardHostApiSetPollingIntervalResponse*
on_set_polling_interval(int64_t /*interval_ms*/, gpointer /*user_data*/) {
  return clipboard_clipboard_host_api_set_polling_interval_response_new();
}

static ClipboardClipboardHostApiStartClipboardListeningResponse*
on_start_clipboard_listening(gpointer user_data) {
  XueHuaNaviteClipboardPlugin* self =
      XUE_HUA_NAVITE_CLIPBOARD_PLUGIN(user_data);
  if (self->change_tracker) {
    self->change_tracker->StartListening();
  }
  return clipboard_clipboard_host_api_start_clipboard_listening_response_new();
}

static ClipboardClipboardHostApiStopClipboardListeningResponse*
on_stop_clipboard_listening(gpointer user_data) {
  XueHuaNaviteClipboardPlugin* self =
      XUE_HUA_NAVITE_CLIPBOARD_PLUGIN(user_data);
  if (self->change_tracker) {
    self->change_tracker->StopListening();
  }
  return clipboard_clipboard_host_api_stop_clipboard_listening_response_new();
}

static const ClipboardClipboardHostApiVTable kHostApiVTable = {
    .write_items = on_write_items,
    .read_items = on_read_items,
    .get_metadata = on_get_metadata,
    .get_change_count = on_get_change_count,
    .clear = on_clear,
    .set_polling_interval = on_set_polling_interval,
    .start_clipboard_listening = on_start_clipboard_listening,
    .stop_clipboard_listening = on_stop_clipboard_listening,
};

static void xue_hua_navite_clipboard_plugin_dispose(GObject* object) {
  XueHuaNaviteClipboardPlugin* self = XUE_HUA_NAVITE_CLIPBOARD_PLUGIN(object);
  if (self->change_tracker) {
    delete self->change_tracker;
    self->change_tracker = nullptr;
  }
  g_clear_object(&self->flutter_api);
  G_OBJECT_CLASS(xue_hua_navite_clipboard_plugin_parent_class)
      ->dispose(object);
}

static void xue_hua_navite_clipboard_plugin_class_init(
    XueHuaNaviteClipboardPluginClass* klass) {
  G_OBJECT_CLASS(klass)->dispose = xue_hua_navite_clipboard_plugin_dispose;
}

static void xue_hua_navite_clipboard_plugin_init(
    XueHuaNaviteClipboardPlugin* self) {
  self->flutter_api = nullptr;
  self->change_tracker =
      new xue_hua_navite_clipboard::ClipboardChangeTracker();
}

void xue_hua_navite_clipboard_plugin_register_with_registrar(
    FlPluginRegistrar* registrar) {
  XueHuaNaviteClipboardPlugin* plugin = XUE_HUA_NAVITE_CLIPBOARD_PLUGIN(
      g_object_new(xue_hua_navite_clipboard_plugin_get_type(), nullptr));

  FlBinaryMessenger* messenger = fl_plugin_registrar_get_messenger(registrar);
  plugin->flutter_api =
      clipboard_clipboard_flutter_api_new(messenger, nullptr);
  if (plugin->change_tracker) {
    plugin->change_tracker->Attach(plugin->flutter_api);
  }

  clipboard_clipboard_host_api_set_method_handlers(
      messenger, nullptr, &kHostApiVTable, g_object_ref(plugin),
      g_object_unref);

  g_object_unref(plugin);
}
