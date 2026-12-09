#include "listener/clipboard_change_tracker.h"

namespace xue_hua_navite_clipboard {

ClipboardChangeTracker::~ClipboardChangeTracker() {
  Detach();
}

void ClipboardChangeTracker::Attach(ClipboardClipboardFlutterApi* flutter_api) {
  flutter_api_ = flutter_api;
  EnsureSignalsConnected();
}

void ClipboardChangeTracker::Detach() {
  is_listening_ = false;
  DisconnectSignals();
  flutter_api_ = nullptr;
}

void ClipboardChangeTracker::StartListening() {
  EnsureSignalsConnected();
  is_listening_ = true;
}

void ClipboardChangeTracker::StopListening() {
  is_listening_ = false;
}

void ClipboardChangeTracker::RecordInternalChange(
    ClipboardWireClipboardBuffer buffer) {
  EnsureSignalsConnected();
  const bool is_primary =
      (buffer ==
       XUE_HUA_NAVITE_CLIPBOARD_WIRE_CLIPBOARD_BUFFER_PRIMARY_SELECTION);
  int64_t count = 0;
  if (is_primary) {
    count = ++primary_change_count_;
    if (primary_signal_id_ != 0) {
      ++pending_internal_primary_changes_;
    }
  } else {
    count = ++general_change_count_;
    if (clipboard_signal_id_ != 0) {
      ++pending_internal_general_changes_;
    }
  }
  EmitChangeEvent(
      is_primary
          ? XUE_HUA_NAVITE_CLIPBOARD_WIRE_CLIPBOARD_BUFFER_PRIMARY_SELECTION
          : XUE_HUA_NAVITE_CLIPBOARD_WIRE_CLIPBOARD_BUFFER_GENERAL,
      count);
}

int64_t ClipboardChangeTracker::GetChangeCount(
    ClipboardWireClipboardBuffer buffer) const {
  if (buffer ==
      XUE_HUA_NAVITE_CLIPBOARD_WIRE_CLIPBOARD_BUFFER_PRIMARY_SELECTION) {
    return primary_change_count_;
  }
  return general_change_count_;
}

void ClipboardChangeTracker::EnsureSignalsConnected() {
  if (gdk_display_get_default() == nullptr) {
    return;
  }
  if (clipboard_signal_id_ == 0) {
    GtkClipboard* general_cb = gtk_clipboard_get(GDK_SELECTION_CLIPBOARD);
    if (general_cb) {
      clipboard_signal_id_ = g_signal_connect(
          general_cb, "owner-change", G_CALLBACK(OnGtkOwnerChange), this);
    }
  }
  if (primary_signal_id_ == 0) {
    GtkClipboard* primary_cb = gtk_clipboard_get(GDK_SELECTION_PRIMARY);
    if (primary_cb) {
      primary_signal_id_ = g_signal_connect(
          primary_cb, "owner-change", G_CALLBACK(OnGtkOwnerChange), this);
    }
  }
}

void ClipboardChangeTracker::DisconnectSignals() {
  if (gdk_display_get_default() == nullptr) {
    clipboard_signal_id_ = 0;
    primary_signal_id_ = 0;
    return;
  }
  if (clipboard_signal_id_ != 0) {
    GtkClipboard* general_cb = gtk_clipboard_get(GDK_SELECTION_CLIPBOARD);
    if (general_cb) {
      g_signal_handler_disconnect(general_cb, clipboard_signal_id_);
    }
    clipboard_signal_id_ = 0;
  }
  if (primary_signal_id_ != 0) {
    GtkClipboard* primary_cb = gtk_clipboard_get(GDK_SELECTION_PRIMARY);
    if (primary_cb) {
      g_signal_handler_disconnect(primary_cb, primary_signal_id_);
    }
    primary_signal_id_ = 0;
  }
}

void ClipboardChangeTracker::EmitChangeEvent(
    ClipboardWireClipboardBuffer buffer,
    int64_t count) {
  if (!is_listening_ || !flutter_api_) {
    return;
  }
  const int64_t now_ms = g_get_real_time() / 1000;
  g_autoptr(ClipboardWireClipboardChangeEvent) change_event =
      clipboard_wire_clipboard_change_event_new(buffer, count, now_ms);
  clipboard_clipboard_flutter_api_on_clipboard_changed(
      flutter_api_, change_event, nullptr, nullptr, nullptr);
}

// static
void ClipboardChangeTracker::OnGtkOwnerChange(GtkClipboard* clipboard,
                                              GdkEvent* /*event*/,
                                              gpointer user_data) {
  auto* self = static_cast<ClipboardChangeTracker*>(user_data);
  if (!self) return;

  const bool is_primary =
      (clipboard == gtk_clipboard_get(GDK_SELECTION_PRIMARY));
  if (is_primary) {
    if (self->pending_internal_primary_changes_ > 0) {
      --self->pending_internal_primary_changes_;
      return;
    }
    const int64_t count = ++self->primary_change_count_;
    self->EmitChangeEvent(
        XUE_HUA_NAVITE_CLIPBOARD_WIRE_CLIPBOARD_BUFFER_PRIMARY_SELECTION,
        count);
  } else {
    if (self->pending_internal_general_changes_ > 0) {
      --self->pending_internal_general_changes_;
      return;
    }
    const int64_t count = ++self->general_change_count_;
    self->EmitChangeEvent(
        XUE_HUA_NAVITE_CLIPBOARD_WIRE_CLIPBOARD_BUFFER_GENERAL, count);
  }
}

}  // namespace xue_hua_navite_clipboard
