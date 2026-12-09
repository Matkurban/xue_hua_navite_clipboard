#include "handlers/clipboard_read_handler.h"

#include <flutter_linux/flutter_linux.h>
#include <gdk-pixbuf/gdk-pixbuf.h>
#include <gtk/gtk.h>

#include <cstring>
#include <string>
#include <vector>

#include "utils/gtk_clipboard_utils.h"

namespace xue_hua_navite_clipboard {

ClipboardClipboardHostApiReadItemsResponse* handle_read_items(
    ClipboardWireClipboardReadOptions* options) {
  ClipboardWireClipboardBuffer buffer =
      options ? clipboard_wire_clipboard_read_options_get_buffer(options)
              : XUE_HUA_NAVITE_CLIPBOARD_WIRE_CLIPBOARD_BUFFER_GENERAL;
  FlValue* requested_custom =
      options ? clipboard_wire_clipboard_read_options_get_requested_custom_formats(
                    options)
              : nullptr;

  GtkClipboard* cb = resolve_gtk_clipboard(buffer);
  bool has_any = false;

  bool has_plain_text = false;
  std::string plain_text;
  g_autofree gchar* text = gtk_clipboard_wait_for_text(cb);
  if (text) {
    plain_text = std::string(text);
    has_plain_text = true;
    has_any = true;
  }

  bool has_html = false;
  std::string html_str;
  std::vector<uint8_t> html_bytes;
  if (read_target_bytes(cb, "text/html", html_bytes)) {
    html_str = std::string(reinterpret_cast<const char*>(html_bytes.data()),
                           html_bytes.size());
    has_html = true;
    has_any = true;
  }

  std::vector<uint8_t> rtf_bytes;
  bool has_rtf = read_target_bytes(cb, "text/rtf", rtf_bytes) ||
                 read_target_bytes(cb, "application/rtf", rtf_bytes);
  if (has_rtf) {
    has_any = true;
  }

  bool has_markdown = false;
  std::string markdown_str;
  std::vector<uint8_t> md_bytes;
  if (read_target_bytes(cb, "text/markdown", md_bytes)) {
    markdown_str = std::string(reinterpret_cast<const char*>(md_bytes.data()),
                               md_bytes.size());
    has_markdown = true;
    has_any = true;
  }

  std::vector<uint8_t> png_bytes;
  bool has_image = false;
  if (read_target_bytes(cb, "image/png", png_bytes)) {
    has_image = true;
    has_any = true;
  } else if (gtk_clipboard_wait_is_image_available(cb)) {
    GdkPixbuf* pixbuf = gtk_clipboard_wait_for_image(cb);
    if (pixbuf) {
      gchar* buf = nullptr;
      gsize buf_size = 0;
      if (gdk_pixbuf_save_to_buffer(pixbuf, &buf, &buf_size, "png", nullptr,
                                    nullptr)) {
        const auto* raw = reinterpret_cast<const uint8_t*>(buf);
        png_bytes.assign(raw, raw + buf_size);
        has_image = true;
        has_any = true;
        g_free(buf);
      }
      g_object_unref(pixbuf);
    }
  }

  bool has_uri = false;
  std::string uri_str;
  std::vector<uint8_t> gnome_bytes;
  ClipboardWireFileCopyMode file_copy_mode =
      XUE_HUA_NAVITE_CLIPBOARD_WIRE_FILE_COPY_MODE_COPY;
  g_autoptr(FlValue) files_list = fl_value_new_list();

  if (read_target_bytes(cb, "x-special/gnome-copied-files", gnome_bytes) ||
      read_target_bytes(cb, "x-special/mate-copied-files", gnome_bytes)) {
    std::string content(reinterpret_cast<const char*>(gnome_bytes.data()),
                        gnome_bytes.size());
    size_t pos = 0;
    bool first_line = true;
    while (pos < content.size()) {
      size_t next = content.find('\n', pos);
      if (next == std::string::npos) next = content.size();
      std::string line = content.substr(pos, next - pos);
      if (!line.empty() && line.back() == '\r') line.pop_back();
      if (first_line) {
        if (line == "cut") {
          file_copy_mode = XUE_HUA_NAVITE_CLIPBOARD_WIRE_FILE_COPY_MODE_CUT;
        }
        first_line = false;
      } else if (!line.empty()) {
        g_autofree gchar* filename =
            g_filename_from_uri(line.c_str(), nullptr, nullptr);
        if (filename) {
          fl_value_append_take(files_list, fl_value_new_string(filename));
        }
      }
      pos = next + 1;
    }
  } else {
    gchar** uris = gtk_clipboard_wait_for_uris(cb);
    if (uris) {
      for (int i = 0; uris[i] != nullptr; ++i) {
        if (g_str_has_prefix(uris[i], "file://")) {
          g_autofree gchar* filename =
              g_filename_from_uri(uris[i], nullptr, nullptr);
          if (filename) {
            fl_value_append_take(files_list, fl_value_new_string(filename));
          }
        } else if (i == 0) {
          uri_str = std::string(uris[i]);
          has_uri = true;
          has_any = true;
        }
      }
      g_strfreev(uris);
    }
  }

  bool has_files = fl_value_get_length(files_list) > 0;
  if (has_files) {
    has_any = true;
  }

  bool has_color = false;
  int64_t color_val = 0;
  std::vector<uint8_t> color_bytes;
  if (read_target_bytes(cb, "application/x-color", color_bytes) &&
      color_bytes.size() >= sizeof(int64_t)) {
    memcpy(&color_val, color_bytes.data(), sizeof(int64_t));
    has_color = true;
    has_any = true;
  }

  g_autoptr(FlValue) custom_entries = fl_value_new_list();
  if (requested_custom &&
      fl_value_get_type(requested_custom) == FL_VALUE_TYPE_LIST) {
    size_t n = fl_value_get_length(requested_custom);
    for (size_t i = 0; i < n; ++i) {
      FlValue* fmt_val = fl_value_get_list_value(requested_custom, i);
      if (fmt_val && fl_value_get_type(fmt_val) == FL_VALUE_TYPE_STRING) {
        const gchar* fmt_name = fl_value_get_string(fmt_val);
        std::vector<uint8_t> cbytes;
        if (fmt_name && read_target_bytes(cb, fmt_name, cbytes) &&
            !cbytes.empty()) {
          g_autoptr(ClipboardWireCustomFormatEntry) entry =
              clipboard_wire_custom_format_entry_new(fmt_name, cbytes.data(),
                                                     cbytes.size());
          fl_value_append_take(
              custom_entries,
              fl_value_new_custom_object(
                  clipboard_wire_custom_format_entry_type_id, G_OBJECT(entry)));
          has_any = true;
        }
      }
    }
  }

  g_autoptr(FlValue) result_list = fl_value_new_list();
  if (has_any) {
    g_autoptr(ClipboardWireClipboardItem) item = clipboard_wire_clipboard_item_new(
        has_plain_text ? plain_text.c_str() : nullptr,
        has_html ? html_str.c_str() : nullptr,
        has_rtf ? rtf_bytes.data() : nullptr,
        has_rtf ? rtf_bytes.size() : 0,
        has_markdown ? markdown_str.c_str() : nullptr,
        has_uri ? uri_str.c_str() : nullptr,
        has_image ? png_bytes.data() : nullptr,
        has_image ? png_bytes.size() : 0,
        "image/png",
        has_files ? files_list : nullptr,
        file_copy_mode,
        has_color ? &color_val : nullptr,
        fl_value_get_length(custom_entries) > 0 ? custom_entries : nullptr);
    fl_value_append_take(
        result_list, fl_value_new_custom_object(
                         clipboard_wire_clipboard_item_type_id, G_OBJECT(item)));
  }

  return clipboard_clipboard_host_api_read_items_response_new(result_list);
}

}  // namespace xue_hua_navite_clipboard
