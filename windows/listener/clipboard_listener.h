#ifndef FLUTTER_PLUGIN_XUE_HUA_NAVITE_CLIPBOARD_CLIPBOARD_LISTENER_H_
#define FLUTTER_PLUGIN_XUE_HUA_NAVITE_CLIPBOARD_CLIPBOARD_LISTENER_H_

#include <windows.h>

#include <flutter/plugin_registrar_windows.h>

#include "clipboard_api.g.h"

namespace xue_hua_navite_clipboard {

class ClipboardListener {
 public:
  ClipboardListener() = default;
  ~ClipboardListener();

  ClipboardListener(const ClipboardListener&) = delete;
  ClipboardListener& operator=(const ClipboardListener&) = delete;

  void Start(flutter::PluginRegistrarWindows* registrar,
             HWND target_window,
             ClipboardFlutterApi* flutter_api);
  void Stop();

 private:
  flutter::PluginRegistrarWindows* registrar_ = nullptr;
  ClipboardFlutterApi* flutter_api_ = nullptr;
  bool is_listening_ = false;
  int window_proc_id_ = -1;
  HWND listening_hwnd_ = nullptr;
  DWORD last_sequence_number_ = 0;
};

}  // namespace xue_hua_navite_clipboard

#endif  // FLUTTER_PLUGIN_XUE_HUA_NAVITE_CLIPBOARD_CLIPBOARD_LISTENER_H_
