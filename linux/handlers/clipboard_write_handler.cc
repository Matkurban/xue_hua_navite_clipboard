#include "handlers/clipboard_write_handler.h"

#include <gtk/gtk.h>

#include <cstring>
#include <string>
#include <vector>

#include "models/stored_clipboard_payload.h"
#include "utils/gtk_clipboard_utils.h"

namespace xue_hua_navite_clipboard {

ClipboardClipboardHostApiWriteItemsResponse* handle_write_items(
    FlValue* items,
    ClipboardWireClipboardWriteOptions* options,
    ClipboardChangeTracker* change_tracker) {
  if (!items || fl_value_get_type(items) != FL_VALUE_TYPE_LIST ||
      fl_value_get_length(items) == 0) {
    return clipboard_clipboard_host_api_write_items_response_new(FALSE);
  }

  FlValue* first_val = fl_value_get_list_value(items, 0);
  if (!first_val || fl_value_get_type(first_val) != FL_VALUE_TYPE_CUSTOM ||
      fl_value_get_custom_type(first_val) !=
          clipboard_wire_clipboard_item_type_id) {
    return clipboard_clipboard_host_api_write_items_response_new(FALSE);
  }
  ClipboardWireClipboardItem* first_item = CLIPBOARD_WIRE_CLIPBOARD_ITEM(
      fl_value_get_custom_value_object(first_val));
  if (!first_item) {
    return clipboard_clipboard_host_api_write_items_response_new(FALSE);
  }

  ClipboardWireClipboardBuffer buffer =
      options ? clipboard_wire_clipboard_write_options_get_buffer(options)
              : XUE_HUA_NAVITE_CLIPBOARD_WIRE_CLIPBOARD_BUFFER_GENERAL;
  gboolean is_sensitive =
      options ? clipboard_wire_clipboard_write_options_get_is_sensitive(options)
              : FALSE;

  auto* payload = new StoredClipboardPayload();
  auto add_str_target = [&](const char* target, const char* str) {
    size_t len = strlen(str);
    payload->target_bytes[target] =
        std::vector<uint8_t>(reinterpret_cast<const uint8_t*>(str),
                             reinterpret_cast<const uint8_t*>(str) + len);
  };
  auto add_bytes_target = [&](const char* target, const uint8_t* ptr,
                              size_t len) {
    payload->target_bytes[target] = std::vector<uint8_t>(ptr, ptr + len);
  };

  if (const gchar* text =
          clipboard_wire_clipboard_item_get_plain_text(first_item)) {
    add_str_target("UTF8_STRING", text);
    add_str_target("STRING", text);
    add_str_target("text/plain;charset=utf-8", text);
    add_str_target("text/plain", text);
  }

  if (const gchar* html = clipboard_wire_clipboard_item_get_html(first_item)) {
    add_str_target("text/html", html);
  }

  size_t rtf_len = 0;
  if (const uint8_t* rtf_bytes =
          clipboard_wire_clipboard_item_get_rtf_bytes(first_item, &rtf_len)) {
    if (rtf_len > 0) {
      add_bytes_target("text/rtf", rtf_bytes, rtf_len);
      add_bytes_target("application/rtf", rtf_bytes, rtf_len);
    }
  }

  if (const gchar* md =
          clipboard_wire_clipboard_item_get_markdown(first_item)) {
    add_str_target("text/markdown", md);
  }

  if (const gchar* uri = clipboard_wire_clipboard_item_get_uri(first_item)) {
    add_str_target("text/uri-list", uri);
  }

  size_t img_len = 0;
  if (const uint8_t* img_bytes =
          clipboard_wire_clipboard_item_get_image_bytes(first_item, &img_len)) {
    if (img_len > 0) {
      add_bytes_target("image/png", img_bytes, img_len);
    }
  }

  FlValue* files_val = clipboard_wire_clipboard_item_get_files(first_item);
  if (files_val && fl_value_get_type(files_val) == FL_VALUE_TYPE_LIST &&
      fl_value_get_length(files_val) > 0) {
    const gchar* mode =
        clipboard_wire_clipboard_item_get_file_copy_mode(first_item) ==
                XUE_HUA_NAVITE_CLIPBOARD_WIRE_FILE_COPY_MODE_CUT
            ? "cut"
            : "copy";

    std::string uri_list_str;
    std::string gnome_str(mode);
    size_t n = fl_value_get_length(files_val);
    for (size_t i = 0; i < n; ++i) {
      FlValue* f = fl_value_get_list_value(files_val, i);
      if (f && fl_value_get_type(f) == FL_VALUE_TYPE_STRING) {
        std::string p = fl_value_get_string(f);
        std::string file_uri;
        if (p.rfind("file://", 0) == 0) {
          file_uri = p;
        } else {
          g_autofree gchar* encoded =
              g_filename_to_uri(p.c_str(), nullptr, nullptr);
          file_uri = encoded ? std::string(encoded) : ("file://" + p);
        }
        uri_list_str += file_uri + "\r\n";
        gnome_str += "\n" + file_uri;
      }
    }
    add_str_target("text/uri-list", uri_list_str.c_str());
    add_str_target("x-special/gnome-copied-files", gnome_str.c_str());
    add_str_target("x-special/mate-copied-files", gnome_str.c_str());
  }

  if (int64_t* color_ptr =
          clipboard_wire_clipboard_item_get_color_value(first_item)) {
    int64_t c = *color_ptr;
    add_bytes_target("application/x-color",
                     reinterpret_cast<const uint8_t*>(&c), sizeof(int64_t));
  }

  FlValue* custom_val =
      clipboard_wire_clipboard_item_get_custom_formats(first_item);
  if (custom_val && fl_value_get_type(custom_val) == FL_VALUE_TYPE_LIST) {
    size_t list_len = fl_value_get_length(custom_val);
    for (size_t i = 0; i < list_len; ++i) {
      FlValue* entry_val = fl_value_get_list_value(custom_val, i);
      if (entry_val && fl_value_get_type(entry_val) == FL_VALUE_TYPE_CUSTOM &&
          fl_value_get_custom_type(entry_val) ==
              clipboard_wire_custom_format_entry_type_id) {
        ClipboardWireCustomFormatEntry* entry =
            CLIPBOARD_WIRE_CUSTOM_FORMAT_ENTRY(
                fl_value_get_custom_value_object(entry_val));
        if (entry) {
          const gchar* fmt =
              clipboard_wire_custom_format_entry_get_format(entry);
          size_t data_len = 0;
          const uint8_t* data =
              clipboard_wire_custom_format_entry_get_data(entry, &data_len);
          if (fmt && data && data_len > 0) {
            add_bytes_target(fmt, data, data_len);
          }
        }
      }
    }
  }

  if (payload->target_bytes.empty()) {
    delete payload;
    return clipboard_clipboard_host_api_write_items_response_new(FALSE);
  }

  if (is_sensitive) {
    add_str_target("x-kde-passwordManagerHint", "secret");
  }

  std::vector<GtkTargetEntry> entries;
  entries.reserve(payload->target_bytes.size());
  guint idx = 0;
  for (const auto& kv : payload->target_bytes) {
    GtkTargetEntry entry;
    entry.target = const_cast<gchar*>(kv.first.c_str());
    entry.flags = 0;
    entry.info = idx++;
    entries.push_back(entry);
  }

  GtkClipboard* cb = resolve_gtk_clipboard(buffer);
  gboolean ok = gtk_clipboard_set_with_data(
      cb, entries.data(), static_cast<guint>(entries.size()),
      clipboard_get_func, clipboard_clear_func, payload);

  if (ok) {
    if (!is_sensitive) {
      gtk_clipboard_set_can_store(cb, entries.data(),
                                  static_cast<gint>(entries.size()));
    }
    if (change_tracker) {
      change_tracker->RecordInternalChange(buffer);
    }
  } else {
    delete payload;
  }

  return clipboard_clipboard_host_api_write_items_response_new(ok);
}

}  // namespace xue_hua_navite_clipboard
