#include "utils/scoped_clipboard.h"

namespace xue_hua_navite_clipboard {

ScopedClipboard::ScopedClipboard(HWND hwnd) {
  for (int i = 0; i < 5; ++i) {
    if (OpenClipboard(hwnd)) {
      opened_ = true;
      break;
    }
    Sleep(15);
  }
}

ScopedClipboard::~ScopedClipboard() {
  if (opened_) {
    CloseClipboard();
  }
}

}  // namespace xue_hua_navite_clipboard
