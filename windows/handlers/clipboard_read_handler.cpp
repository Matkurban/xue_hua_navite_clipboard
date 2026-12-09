#include "handlers/clipboard_read_handler.h"

#include <shellapi.h>
#include <shlobj.h>

#include <cstring>
#include <cwchar>
#include <string>
#include <vector>

#include "imaging/clipboard_image_codec.h"
#include "utils/clipboard_encoding.h"
#include "utils/scoped_clipboard.h"

namespace xue_hua_navite_clipboard {

ErrorOr<::flutter::EncodableList> ClipboardReadHandler::ReadItems(
    HWND target_window,
    const WireClipboardReadOptions& options) {
  ScopedClipboard clip(target_window);
  if (!clip.IsOpen()) {
    return FlutterError("CLIPBOARD_BUSY", "Failed to open Windows clipboard.");
  }

  WireClipboardItem item(WireFileCopyMode::kCopy);
  bool has_any = false;

  // 1. Plain Text
  if (IsClipboardFormatAvailable(CF_UNICODETEXT)) {
    HANDLE hdata = GetClipboardData(CF_UNICODETEXT);
    if (hdata) {
      const size_t max_chars = GlobalSize(hdata) / sizeof(wchar_t);
      const wchar_t* wstr = static_cast<const wchar_t*>(GlobalLock(hdata));
      if (wstr) {
        if (max_chars > 0) {
          const size_t len = wcsnlen(wstr, max_chars);
          item.set_plain_text(WideToUtf8(std::wstring(wstr, len)));
          has_any = true;
        }
        GlobalUnlock(hdata);
      }
    }
  }

  // 2. HTML
  UINT cf_html = RegisterClipboardFormatW(L"HTML Format");
  if (cf_html != 0 && IsClipboardFormatAvailable(cf_html)) {
    HANDLE hdata = GetClipboardData(cf_html);
    if (hdata) {
      const size_t sz = GlobalSize(hdata);
      const char* cstr = static_cast<const char*>(GlobalLock(hdata));
      if (cstr) {
        if (sz > 0) {
          const size_t len = strnlen(cstr, sz);
          std::string raw_html(cstr, len);
          item.set_html(ParseCfHtmlPayload(raw_html));
          has_any = true;
        }
        GlobalUnlock(hdata);
      }
    }
  }

  // 3. RTF
  UINT cf_rtf = RegisterClipboardFormatW(L"Rich Text Format");
  if (cf_rtf != 0 && IsClipboardFormatAvailable(cf_rtf)) {
    HANDLE hdata = GetClipboardData(cf_rtf);
    if (hdata) {
      size_t sz = GlobalSize(hdata);
      const uint8_t* ptr = static_cast<const uint8_t*>(GlobalLock(hdata));
      if (ptr) {
        if (sz > 0) {
          while (sz > 0 && ptr[sz - 1] == 0) --sz;
          item.set_rtf_bytes(std::vector<uint8_t>(ptr, ptr + sz));
          has_any = true;
        }
        GlobalUnlock(hdata);
      }
    }
  }

  // 4. Markdown
  UINT cf_md = RegisterClipboardFormatW(L"text/markdown");
  if (cf_md != 0 && IsClipboardFormatAvailable(cf_md)) {
    HANDLE hdata = GetClipboardData(cf_md);
    if (hdata) {
      const size_t sz = GlobalSize(hdata);
      const char* cstr = static_cast<const char*>(GlobalLock(hdata));
      if (cstr) {
        if (sz > 0) {
          const size_t len = strnlen(cstr, sz);
          item.set_markdown(std::string(cstr, len));
          has_any = true;
        }
        GlobalUnlock(hdata);
      }
    }
  }

  // 5. URI
  UINT cf_url = RegisterClipboardFormatW(L"UniformResourceLocatorW");
  if (cf_url != 0 && IsClipboardFormatAvailable(cf_url)) {
    HANDLE hdata = GetClipboardData(cf_url);
    if (hdata) {
      const size_t max_chars = GlobalSize(hdata) / sizeof(wchar_t);
      const wchar_t* wstr = static_cast<const wchar_t*>(GlobalLock(hdata));
      if (wstr) {
        if (max_chars > 0) {
          const size_t len = wcsnlen(wstr, max_chars);
          item.set_uri(WideToUtf8(std::wstring(wstr, len)));
          has_any = true;
        }
        GlobalUnlock(hdata);
      }
    }
  }

  // 6. Image (Prefer PNG, then CF_BITMAP, then CF_DIB / CF_DIBV5)
  UINT cf_png = RegisterClipboardFormatW(L"PNG");
  UINT cf_mime_png = RegisterClipboardFormatW(L"image/png");
  std::vector<uint8_t> image_bytes;
  if (cf_png != 0 && IsClipboardFormatAvailable(cf_png)) {
    HANDLE hdata = GetClipboardData(cf_png);
    if (hdata) {
      size_t sz = GlobalSize(hdata);
      const uint8_t* ptr = static_cast<const uint8_t*>(GlobalLock(hdata));
      if (ptr) {
        if (sz > 0) {
          sz = EffectivePngSize(ptr, sz);
          image_bytes.assign(ptr, ptr + sz);
        }
        GlobalUnlock(hdata);
      }
    }
  }
  if (image_bytes.empty() && cf_mime_png != 0 &&
      IsClipboardFormatAvailable(cf_mime_png)) {
    HANDLE hdata = GetClipboardData(cf_mime_png);
    if (hdata) {
      size_t sz = GlobalSize(hdata);
      const uint8_t* ptr = static_cast<const uint8_t*>(GlobalLock(hdata));
      if (ptr) {
        if (sz > 0) {
          sz = EffectivePngSize(ptr, sz);
          image_bytes.assign(ptr, ptr + sz);
        }
        GlobalUnlock(hdata);
      }
    }
  }
  if (image_bytes.empty() && IsClipboardFormatAvailable(CF_BITMAP)) {
    HANDLE hbm = GetClipboardData(CF_BITMAP);
    if (hbm) {
      image_bytes = ConvertHBitmapToPng(static_cast<HBITMAP>(hbm));
    }
  }
  if (image_bytes.empty() && IsClipboardFormatAvailable(CF_DIB)) {
    HANDLE hdib = GetClipboardData(CF_DIB);
    if (hdib) {
      image_bytes = ConvertDibToPng(hdib);
    }
  }
  if (image_bytes.empty() && IsClipboardFormatAvailable(CF_DIBV5)) {
    HANDLE hdib = GetClipboardData(CF_DIBV5);
    if (hdib) {
      image_bytes = ConvertDibToPng(hdib);
    }
  }

  if (!image_bytes.empty()) {
    item.set_image_bytes(image_bytes);
    item.set_image_mime_type("image/png");
    has_any = true;
  }

  // 7. Files (CF_HDROP + Preferred DropEffect)
  if (IsClipboardFormatAvailable(CF_HDROP)) {
    HANDLE hdrop = GetClipboardData(CF_HDROP);
    if (hdrop) {
      HDROP drop = static_cast<HDROP>(GlobalLock(hdrop));
      if (drop) {
        UINT file_count = DragQueryFileW(drop, 0xFFFFFFFF, nullptr, 0);
        ::flutter::EncodableList files;
        for (UINT i = 0; i < file_count; ++i) {
          UINT char_len = DragQueryFileW(drop, i, nullptr, 0);
          if (char_len > 0) {
            std::wstring wpath(static_cast<size_t>(char_len) + 1, L'\0');
            DragQueryFileW(drop, i, wpath.data(), char_len + 1);
            wpath.resize(char_len);
            files.push_back(::flutter::EncodableValue(WideToUtf8(wpath)));
          }
        }
        GlobalUnlock(hdrop);
        if (!files.empty()) {
          item.set_files(files);
          has_any = true;
        }
      }
    }

    WireFileCopyMode copy_mode = WireFileCopyMode::kCopy;
    UINT cf_effect = RegisterClipboardFormatW(L"Preferred DropEffect");
    if (cf_effect != 0 && IsClipboardFormatAvailable(cf_effect)) {
      HANDLE heffect = GetClipboardData(cf_effect);
      if (heffect && GlobalSize(heffect) >= sizeof(DWORD)) {
        const DWORD* effect_ptr =
            static_cast<const DWORD*>(GlobalLock(heffect));
        if (effect_ptr) {
          if ((*effect_ptr & DROPEFFECT_MOVE) != 0) {
            copy_mode = WireFileCopyMode::kCut;
          }
          GlobalUnlock(heffect);
        }
      }
    }
    item.set_file_copy_mode(copy_mode);
  }

  // 8. Color
  UINT cf_color = RegisterClipboardFormatW(L"application/x-color");
  if (cf_color != 0 && IsClipboardFormatAvailable(cf_color)) {
    HANDLE hdata = GetClipboardData(cf_color);
    if (hdata && GlobalSize(hdata) >= sizeof(int64_t)) {
      const int64_t* cptr = static_cast<const int64_t*>(GlobalLock(hdata));
      if (cptr) {
        item.set_color_value(*cptr);
        has_any = true;
        GlobalUnlock(hdata);
      }
    }
  }

  // 9. Requested Custom Formats
  ::flutter::EncodableList custom_entries;
  for (const auto& fmt_entry : options.requested_custom_formats()) {
    if (const auto* fmt_name = std::get_if<std::string>(&fmt_entry)) {
      UINT cf_custom = RegisterClipboardFormatW(Utf8ToWide(*fmt_name).c_str());
      if (cf_custom != 0 && IsClipboardFormatAvailable(cf_custom)) {
        HANDLE hdata = GetClipboardData(cf_custom);
        if (hdata) {
          const size_t sz = GlobalSize(hdata);
          const uint8_t* ptr = static_cast<const uint8_t*>(GlobalLock(hdata));
          if (ptr) {
            if (sz > 0) {
              std::vector<uint8_t> bytes(ptr, ptr + sz);
              custom_entries.push_back(
                  ::flutter::CustomEncodableValue(
                      WireCustomFormatEntry(*fmt_name, bytes)));
              has_any = true;
            }
            GlobalUnlock(hdata);
          }
        }
      }
    }
  }
  if (!custom_entries.empty()) {
    item.set_custom_formats(custom_entries);
  }

  ::flutter::EncodableList items_out;
  if (has_any) {
    items_out.push_back(::flutter::CustomEncodableValue(item));
  }
  return items_out;
}

}  // namespace xue_hua_navite_clipboard
