#include "listener/clipboard_listener.h"

#include <chrono>
#include <optional>

namespace xue_hua_navite_clipboard {

ClipboardListener::~ClipboardListener() {
  Stop();
}

void ClipboardListener::Start(flutter::PluginRegistrarWindows* registrar,
                              HWND target_window,
                              ClipboardFlutterApi* flutter_api) {
  Stop();
  registrar_ = registrar;
  flutter_api_ = flutter_api;
  is_listening_ = true;
  last_sequence_number_ = GetClipboardSequenceNumber();

  if (!target_window || !registrar_) {
    return;
  }

  if (AddClipboardFormatListener(target_window)) {
    listening_hwnd_ = target_window;
    window_proc_id_ = registrar_->RegisterTopLevelWindowProcDelegate(
        [this](HWND /*hWnd*/, UINT message, WPARAM /*wParam*/,
               LPARAM /*lParam*/) -> std::optional<LRESULT> {
          if (message == WM_CLIPBOARDUPDATE && is_listening_ && flutter_api_) {
            DWORD seq = GetClipboardSequenceNumber();
            if (seq != last_sequence_number_) {
              last_sequence_number_ = seq;
              auto now_ms =
                  std::chrono::duration_cast<std::chrono::milliseconds>(
                      std::chrono::system_clock::now().time_since_epoch())
                      .count();
              flutter_api_->OnClipboardChanged(
                  WireClipboardChangeEvent(
                      WireClipboardBuffer::kGeneral,
                      static_cast<int64_t>(seq),
                      static_cast<int64_t>(now_ms)),
                  []() {},
                  [](const FlutterError& /*error*/) {});
            }
          }
          return std::nullopt;
        });
  }
}

void ClipboardListener::Stop() {
  is_listening_ = false;
  if (window_proc_id_ != -1 && registrar_) {
    registrar_->UnregisterTopLevelWindowProcDelegate(window_proc_id_);
    window_proc_id_ = -1;
  }
  if (listening_hwnd_) {
    RemoveClipboardFormatListener(listening_hwnd_);
    listening_hwnd_ = nullptr;
  }
  flutter_api_ = nullptr;
}

}  // namespace xue_hua_navite_clipboard
