#ifndef FLUTTER_PLUGIN_XUE_HUA_NAVITE_CLIPBOARD_SCOPED_CLIPBOARD_H_
#define FLUTTER_PLUGIN_XUE_HUA_NAVITE_CLIPBOARD_SCOPED_CLIPBOARD_H_

#include <windows.h>

namespace xue_hua_navite_clipboard {

// RAII Clipboard Guard with retry logic.
class ScopedClipboard {
 public:
  explicit ScopedClipboard(HWND hwnd);
  ~ScopedClipboard();

  ScopedClipboard(const ScopedClipboard&) = delete;
  ScopedClipboard& operator=(const ScopedClipboard&) = delete;

  bool IsOpen() const { return opened_; }

 private:
  bool opened_ = false;
};

}  // namespace xue_hua_navite_clipboard

#endif  // FLUTTER_PLUGIN_XUE_HUA_NAVITE_CLIPBOARD_SCOPED_CLIPBOARD_H_
