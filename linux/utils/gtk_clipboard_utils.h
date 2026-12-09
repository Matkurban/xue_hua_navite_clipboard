#ifndef FLUTTER_PLUGIN_XUE_HUA_NAVITE_CLIPBOARD_GTK_CLIPBOARD_UTILS_H_
#define FLUTTER_PLUGIN_XUE_HUA_NAVITE_CLIPBOARD_GTK_CLIPBOARD_UTILS_H_

#include <gtk/gtk.h>

#include <cstdint>
#include <vector>

#include "clipboard_api.g.h"

namespace xue_hua_navite_clipboard {

GtkClipboard* resolve_gtk_clipboard(ClipboardWireClipboardBuffer buffer);

bool read_target_bytes(GtkClipboard* clipboard,
                       const char* target_str,
                       std::vector<uint8_t>& out);

void clipboard_get_func(GtkClipboard* clipboard,
                        GtkSelectionData* selection_data,
                        guint info,
                        gpointer user_data);

void clipboard_clear_func(GtkClipboard* clipboard, gpointer user_data);

}  // namespace xue_hua_navite_clipboard

#endif  // FLUTTER_PLUGIN_XUE_HUA_NAVITE_CLIPBOARD_GTK_CLIPBOARD_UTILS_H_
