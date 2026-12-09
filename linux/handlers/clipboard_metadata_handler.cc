#include "handlers/clipboard_metadata_handler.h"

#include <flutter_linux/flutter_linux.h>
#include <gtk/gtk.h>

#include <cstring>

#include "utils/gtk_clipboard_utils.h"

namespace xue_hua_navite_clipboard {

void handle_get_metadata(
    ClipboardWireClipboardBufferTarget* target,
    gboolean /*detect_patterns*/,
    ClipboardClipboardHostApiResponseHandle* response_handle,
    ClipboardChangeTracker* change_tracker) {
  ClipboardWireClipboardBuffer buffer =
      target ? clipboard_wire_clipboard_buffer_target_get_buffer(target)
             : XUE_HUA_NAVITE_CLIPBOARD_WIRE_CLIPBOARD_BUFFER_GENERAL;

  GtkClipboard* cb = resolve_gtk_clipboard(buffer);
  const int64_t change_count =
      change_tracker ? change_tracker->GetChangeCount(buffer) : 0;

  g_autoptr(FlValue) raw_formats = fl_value_new_list();
  g_autoptr(FlValue) detected_patterns = fl_value_new_list();

  bool has_text = gtk_clipboard_wait_is_text_available(cb) != FALSE;
  bool has_image = gtk_clipboard_wait_is_image_available(cb) != FALSE;
  bool has_uris = gtk_clipboard_wait_is_uris_available(cb) != FALSE;
  bool has_html = false;
  bool has_rtf = false;
  bool has_md = false;
  bool has_files = false;
  bool has_color = false;

  GdkAtom* targets = nullptr;
  gint n_targets = 0;
  if (gtk_clipboard_wait_for_targets(cb, &targets, &n_targets) && targets) {
    for (gint i = 0; i < n_targets; ++i) {
      g_autofree gchar* name = gdk_atom_name(targets[i]);
      if (name) {
        fl_value_append_take(raw_formats, fl_value_new_string(name));
        if (strcmp(name, "text/html") == 0) has_html = true;
        if (strcmp(name, "text/rtf") == 0 ||
            strcmp(name, "application/rtf") == 0) {
          has_rtf = true;
        }
        if (strcmp(name, "text/markdown") == 0) has_md = true;
        if (strcmp(name, "x-special/gnome-copied-files") == 0 ||
            strcmp(name, "x-special/mate-copied-files") == 0) {
          has_files = true;
        }
        if (strcmp(name, "application/x-color") == 0) has_color = true;
      }
    }
    g_free(targets);
  }

  if (!has_files && has_uris) {
    gchar** uris = gtk_clipboard_wait_for_uris(cb);
    if (uris) {
      for (int i = 0; uris[i] != nullptr; ++i) {
        if (g_str_has_prefix(uris[i], "file://")) {
          has_files = true;
          break;
        }
      }
      g_strfreev(uris);
    }
  }

  g_autoptr(ClipboardWireClipboardMetadata) meta =
      clipboard_wire_clipboard_metadata_new(
          change_count,
          nullptr,
          fl_value_get_length(raw_formats) > 0 ? 1 : 0,
          has_text,
          has_html,
          has_rtf,
          has_md,
          has_uris,
          has_image,
          has_files,
          has_color,
          raw_formats,
          detected_patterns);

  clipboard_clipboard_host_api_respond_get_metadata(response_handle, meta);
}

}  // namespace xue_hua_navite_clipboard
