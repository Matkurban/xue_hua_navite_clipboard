#include "utils/gtk_clipboard_utils.h"

#include "models/stored_clipboard_payload.h"

namespace xue_hua_navite_clipboard {

GtkClipboard* resolve_gtk_clipboard(ClipboardWireClipboardBuffer buffer) {
  if (buffer ==
      XUE_HUA_NAVITE_CLIPBOARD_WIRE_CLIPBOARD_BUFFER_PRIMARY_SELECTION) {
    return gtk_clipboard_get(GDK_SELECTION_PRIMARY);
  }
  return gtk_clipboard_get(GDK_SELECTION_CLIPBOARD);
}

bool read_target_bytes(GtkClipboard* clipboard,
                       const char* target_str,
                       std::vector<uint8_t>& out) {
  GdkAtom atom = gdk_atom_intern(target_str, FALSE);
  GtkSelectionData* sdata = gtk_clipboard_wait_for_contents(clipboard, atom);
  if (!sdata) return false;
  gint len = gtk_selection_data_get_length(sdata);
  const guchar* data = gtk_selection_data_get_data(sdata);
  bool success = false;
  if (data && len > 0) {
    out.assign(data, data + len);
    success = true;
  }
  gtk_selection_data_free(sdata);
  return success;
}

void clipboard_get_func(GtkClipboard* /*clipboard*/,
                        GtkSelectionData* selection_data,
                        guint /*info*/,
                        gpointer user_data) {
  auto* payload = static_cast<StoredClipboardPayload*>(user_data);
  if (!payload) return;

  GdkAtom target = gtk_selection_data_get_target(selection_data);
  g_autofree gchar* target_name = gdk_atom_name(target);
  if (!target_name) return;

  auto it = payload->target_bytes.find(target_name);
  if (it != payload->target_bytes.end()) {
    gtk_selection_data_set(selection_data, target, 8, it->second.data(),
                           static_cast<gint>(it->second.size()));
  }
}

void clipboard_clear_func(GtkClipboard* /*clipboard*/, gpointer user_data) {
  auto* payload = static_cast<StoredClipboardPayload*>(user_data);
  delete payload;
}

}  // namespace xue_hua_navite_clipboard
