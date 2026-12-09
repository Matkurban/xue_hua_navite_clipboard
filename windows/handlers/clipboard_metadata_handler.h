#ifndef FLUTTER_PLUGIN_XUE_HUA_NAVITE_CLIPBOARD_CLIPBOARD_METADATA_HANDLER_H_
#define FLUTTER_PLUGIN_XUE_HUA_NAVITE_CLIPBOARD_CLIPBOARD_METADATA_HANDLER_H_

#include <windows.h>

#include "clipboard_api.g.h"

namespace xue_hua_navite_clipboard {

class ClipboardMetadataHandler {
 public:
  static WireClipboardMetadata GetMetadata(HWND target_window);
};

}  // namespace xue_hua_navite_clipboard

#endif  // FLUTTER_PLUGIN_XUE_HUA_NAVITE_CLIPBOARD_CLIPBOARD_METADATA_HANDLER_H_
