#include "xue_hua_navite_clipboard_plugin.h"

#include <memory>

#include "handlers/clipboard_metadata_handler.h"
#include "handlers/clipboard_read_handler.h"
#include "handlers/clipboard_write_handler.h"
#include "utils/scoped_clipboard.h"

namespace xue_hua_navite_clipboard {

// static
void XueHuaNaviteClipboardPlugin::RegisterWithRegistrar(
    flutter::PluginRegistrarWindows *registrar) {
  auto plugin = std::make_unique<XueHuaNaviteClipboardPlugin>(registrar);
  ClipboardHostApi::SetUp(registrar->messenger(), plugin.get());
  registrar->AddPlugin(std::move(plugin));
}

XueHuaNaviteClipboardPlugin::XueHuaNaviteClipboardPlugin(
    flutter::PluginRegistrarWindows *registrar)
    : registrar_(registrar) {
  if (registrar_ && registrar_->messenger()) {
    flutter_api_ =
        std::make_unique<ClipboardFlutterApi>(registrar_->messenger());
  }
}

XueHuaNaviteClipboardPlugin::~XueHuaNaviteClipboardPlugin() {
  StopClipboardListening();
  if (registrar_ && registrar_->messenger()) {
    ClipboardHostApi::SetUp(registrar_->messenger(), nullptr);
  }
}

HWND XueHuaNaviteClipboardPlugin::GetTargetWindow() const {
  if (registrar_ && registrar_->GetView()) {
    HWND view_hwnd = registrar_->GetView()->GetNativeWindow();
    if (view_hwnd) {
      HWND root = GetAncestor(view_hwnd, GA_ROOT);
      return root ? root : view_hwnd;
    }
  }
  return nullptr;
}

std::optional<FlutterError>
XueHuaNaviteClipboardPlugin::StartClipboardListening() {
  listener_.Start(registrar_, GetTargetWindow(), flutter_api_.get());
  return std::nullopt;
}

std::optional<FlutterError>
XueHuaNaviteClipboardPlugin::StopClipboardListening() {
  listener_.Stop();
  return std::nullopt;
}

ErrorOr<bool> XueHuaNaviteClipboardPlugin::WriteItems(
    const ::flutter::EncodableList& items,
    const WireClipboardWriteOptions& options) {
  return ClipboardWriteHandler::WriteItems(GetTargetWindow(), items, options);
}

ErrorOr<::flutter::EncodableList> XueHuaNaviteClipboardPlugin::ReadItems(
    const WireClipboardReadOptions& options) {
  return ClipboardReadHandler::ReadItems(GetTargetWindow(), options);
}

void XueHuaNaviteClipboardPlugin::GetMetadata(
    const WireClipboardBufferTarget& /*target*/,
    bool /*detect_patterns*/,
    std::function<void(ErrorOr<WireClipboardMetadata> reply)> result) {
  result(ClipboardMetadataHandler::GetMetadata(GetTargetWindow()));
}

ErrorOr<int64_t> XueHuaNaviteClipboardPlugin::GetChangeCount(
    const WireClipboardBufferTarget& /*target*/) {
  DWORD seq = GetClipboardSequenceNumber();
  return static_cast<int64_t>(seq);
}

ErrorOr<bool> XueHuaNaviteClipboardPlugin::Clear(
    const WireClipboardBufferTarget& /*target*/) {
  ScopedClipboard clip(GetTargetWindow());
  if (!clip.IsOpen()) {
    return FlutterError("CLIPBOARD_BUSY", "Failed to open Windows clipboard.");
  }
  EmptyClipboard();
  return true;
}

std::optional<FlutterError> XueHuaNaviteClipboardPlugin::SetPollingInterval(
    int64_t /*interval_ms*/) {
  return std::nullopt;
}

}  // namespace xue_hua_navite_clipboard
