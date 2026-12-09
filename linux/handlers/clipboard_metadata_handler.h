#ifndef FLUTTER_PLUGIN_XUE_HUA_NAVITE_CLIPBOARD_CLIPBOARD_METADATA_HANDLER_H_
#define FLUTTER_PLUGIN_XUE_HUA_NAVITE_CLIPBOARD_CLIPBOARD_METADATA_HANDLER_H_

#include "clipboard_api.g.h"
#include "listener/clipboard_change_tracker.h"

namespace xue_hua_navite_clipboard {

void handle_get_metadata(
    ClipboardWireClipboardBufferTarget* target,
    gboolean detect_patterns,
    ClipboardClipboardHostApiResponseHandle* response_handle,
    ClipboardChangeTracker* change_tracker);

}  // namespace xue_hua_navite_clipboard

#endif  // FLUTTER_PLUGIN_XUE_HUA_NAVITE_CLIPBOARD_CLIPBOARD_METADATA_HANDLER_H_
