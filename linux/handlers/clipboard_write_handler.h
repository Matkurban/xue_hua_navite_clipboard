#ifndef FLUTTER_PLUGIN_XUE_HUA_NAVITE_CLIPBOARD_CLIPBOARD_WRITE_HANDLER_H_
#define FLUTTER_PLUGIN_XUE_HUA_NAVITE_CLIPBOARD_CLIPBOARD_WRITE_HANDLER_H_

#include <flutter_linux/flutter_linux.h>

#include "clipboard_api.g.h"
#include "listener/clipboard_change_tracker.h"

namespace xue_hua_navite_clipboard {

ClipboardClipboardHostApiWriteItemsResponse* handle_write_items(
    FlValue* items,
    ClipboardWireClipboardWriteOptions* options,
    ClipboardChangeTracker* change_tracker);

}  // namespace xue_hua_navite_clipboard

#endif  // FLUTTER_PLUGIN_XUE_HUA_NAVITE_CLIPBOARD_CLIPBOARD_WRITE_HANDLER_H_
