#ifndef FLUTTER_PLUGIN_XUE_HUA_NAVITE_CLIPBOARD_CLIPBOARD_WRITE_HANDLER_H_
#define FLUTTER_PLUGIN_XUE_HUA_NAVITE_CLIPBOARD_CLIPBOARD_WRITE_HANDLER_H_

#include <windows.h>

#include "clipboard_api.g.h"

namespace xue_hua_navite_clipboard {

class ClipboardWriteHandler {
 public:
  static ErrorOr<bool> WriteItems(
      HWND target_window,
      const ::flutter::EncodableList& items,
      const WireClipboardWriteOptions& options);
};

}  // namespace xue_hua_navite_clipboard

#endif  // FLUTTER_PLUGIN_XUE_HUA_NAVITE_CLIPBOARD_CLIPBOARD_WRITE_HANDLER_H_
