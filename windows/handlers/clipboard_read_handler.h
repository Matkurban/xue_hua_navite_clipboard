#ifndef FLUTTER_PLUGIN_XUE_HUA_NAVITE_CLIPBOARD_CLIPBOARD_READ_HANDLER_H_
#define FLUTTER_PLUGIN_XUE_HUA_NAVITE_CLIPBOARD_CLIPBOARD_READ_HANDLER_H_

#include <windows.h>

#include "clipboard_api.g.h"

namespace xue_hua_navite_clipboard {

class ClipboardReadHandler {
 public:
  static ErrorOr<::flutter::EncodableList> ReadItems(
      HWND target_window,
      const WireClipboardReadOptions& options);
};

}  // namespace xue_hua_navite_clipboard

#endif  // FLUTTER_PLUGIN_XUE_HUA_NAVITE_CLIPBOARD_CLIPBOARD_READ_HANDLER_H_
