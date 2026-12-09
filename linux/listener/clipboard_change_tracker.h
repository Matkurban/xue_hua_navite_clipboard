#ifndef FLUTTER_PLUGIN_XUE_HUA_NAVITE_CLIPBOARD_CLIPBOARD_CHANGE_TRACKER_H_
#define FLUTTER_PLUGIN_XUE_HUA_NAVITE_CLIPBOARD_CLIPBOARD_CHANGE_TRACKER_H_

#include <gtk/gtk.h>

#include <cstdint>

#include "clipboard_api.g.h"

namespace xue_hua_navite_clipboard {

class ClipboardChangeTracker {
 public:
  ClipboardChangeTracker() = default;
  ~ClipboardChangeTracker();

  ClipboardChangeTracker(const ClipboardChangeTracker&) = delete;
  ClipboardChangeTracker& operator=(const ClipboardChangeTracker&) = delete;

  void Attach(ClipboardClipboardFlutterApi* flutter_api);
  void Detach();

  void StartListening();
  void StopListening();

  void RecordInternalChange(ClipboardWireClipboardBuffer buffer);
  int64_t GetChangeCount(ClipboardWireClipboardBuffer buffer) const;

 private:
  void EnsureSignalsConnected();
  void DisconnectSignals();
  void EmitChangeEvent(ClipboardWireClipboardBuffer buffer, int64_t count);

  static void OnGtkOwnerChange(GtkClipboard* clipboard,
                               GdkEvent* event,
                               gpointer user_data);

  ClipboardClipboardFlutterApi* flutter_api_ = nullptr;
  bool is_listening_ = false;
  gulong clipboard_signal_id_ = 0;
  gulong primary_signal_id_ = 0;
  int64_t general_change_count_ = 0;
  int64_t primary_change_count_ = 0;
  int pending_internal_general_changes_ = 0;
  int pending_internal_primary_changes_ = 0;
};

}  // namespace xue_hua_navite_clipboard

#endif  // FLUTTER_PLUGIN_XUE_HUA_NAVITE_CLIPBOARD_CLIPBOARD_CHANGE_TRACKER_H_
