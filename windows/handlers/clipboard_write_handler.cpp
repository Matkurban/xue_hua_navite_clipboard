#include "handlers/clipboard_write_handler.h"

#include <shellapi.h>
#include <shlobj.h>

#include <cstring>
#include <string>
#include <vector>

#include "imaging/clipboard_image_codec.h"
#include "utils/clipboard_encoding.h"
#include "utils/scoped_clipboard.h"

namespace xue_hua_navite_clipboard {

ErrorOr<bool> ClipboardWriteHandler::WriteItems(
    HWND target_window,
    const ::flutter::EncodableList& items,
    const WireClipboardWriteOptions& options) {
  if (items.empty()) {
    return false;
  }

  const auto* custom_val = std::get_if<flutter::CustomEncodableValue>(&items[0]);
  if (!custom_val || custom_val->type() != typeid(WireClipboardItem)) {
    return false;
  }
  const auto& item = std::any_cast<const WireClipboardItem&>(*custom_val);

  const bool is_sensitive = options.is_sensitive();
  const bool is_transient = options.is_transient();
  const bool local_only = options.local_only();

  ScopedClipboard clip(target_window);
  if (!clip.IsOpen()) {
    return FlutterError("CLIPBOARD_BUSY", "Failed to open Windows clipboard.");
  }
  EmptyClipboard();

  // 1. Plain text
  if (const std::string* plain_text = item.plain_text()) {
    std::wstring wide = Utf8ToWide(*plain_text);
    WriteGlobalBytes(CF_UNICODETEXT, wide.c_str(),
                     (wide.size() + 1) * sizeof(wchar_t));
  }

  // 2. HTML Format
  if (const std::string* html = item.html()) {
    UINT cf_html = RegisterClipboardFormatW(L"HTML Format");
    if (cf_html != 0) {
      std::string payload = BuildCfHtmlPayload(*html);
      WriteGlobalBytes(cf_html, payload.c_str(), payload.size() + 1);
    }
  }

  // 3. Rich Text Format (RTF)
  if (const std::vector<uint8_t>* rtf_bytes = item.rtf_bytes()) {
    UINT cf_rtf = RegisterClipboardFormatW(L"Rich Text Format");
    if (cf_rtf != 0 && !rtf_bytes->empty()) {
      WriteGlobalBytes(cf_rtf, rtf_bytes->data(), rtf_bytes->size());
    }
  }

  // 4. Markdown
  if (const std::string* md = item.markdown()) {
    UINT cf_md = RegisterClipboardFormatW(L"text/markdown");
    if (cf_md != 0) {
      WriteGlobalBytes(cf_md, md->c_str(), md->size() + 1);
    }
  }

  // 5. URI / URL
  if (const std::string* uri = item.uri()) {
    UINT cf_url = RegisterClipboardFormatW(L"UniformResourceLocatorW");
    if (cf_url != 0) {
      std::wstring wide_url = Utf8ToWide(*uri);
      WriteGlobalBytes(cf_url, wide_url.c_str(),
                       (wide_url.size() + 1) * sizeof(wchar_t));
    }
  }

  // 6. Image (PNG + CF_DIB so Paint/Office/etc. can paste)
  if (const std::vector<uint8_t>* img_bytes = item.image_bytes()) {
    if (!img_bytes->empty()) {
      UINT cf_png = RegisterClipboardFormatW(L"PNG");
      if (cf_png != 0) {
        WriteGlobalBytes(cf_png, img_bytes->data(), img_bytes->size());
      }
      UINT cf_mime_png = RegisterClipboardFormatW(L"image/png");
      if (cf_mime_png != 0) {
        WriteGlobalBytes(cf_mime_png, img_bytes->data(), img_bytes->size());
      }
      HGLOBAL hdib = ConvertPngToDib(img_bytes->data(), img_bytes->size());
      if (hdib) {
        if (!SetClipboardData(CF_DIB, hdib)) {
          GlobalFree(hdib);
        }
      }
    }
  }

  // 7. Files (CF_HDROP + Preferred DropEffect)
  if (const ::flutter::EncodableList* files_list = item.files()) {
    std::vector<wchar_t> multi_sz;
    for (const auto& f : *files_list) {
      if (const auto* path_str = std::get_if<std::string>(&f)) {
        std::wstring wpath = Utf8ToWide(*path_str);
        if (!wpath.empty()) {
          multi_sz.insert(multi_sz.end(), wpath.begin(), wpath.end());
          multi_sz.push_back(L'\0');
        }
      }
    }
    if (!multi_sz.empty()) {
      multi_sz.push_back(L'\0');
      size_t total_size =
          sizeof(DROPFILES) + multi_sz.size() * sizeof(wchar_t);
      HGLOBAL hdrop = GlobalAlloc(GMEM_MOVEABLE | GMEM_ZEROINIT, total_size);
      if (hdrop) {
        auto* df = static_cast<DROPFILES*>(GlobalLock(hdrop));
        if (df) {
          df->pFiles = sizeof(DROPFILES);
          df->fWide = TRUE;
          std::memcpy(reinterpret_cast<uint8_t*>(df) + sizeof(DROPFILES),
                      multi_sz.data(), multi_sz.size() * sizeof(wchar_t));
          GlobalUnlock(hdrop);
          if (!SetClipboardData(CF_HDROP, hdrop)) {
            GlobalFree(hdrop);
          }
        } else {
          GlobalFree(hdrop);
        }
      }

      DWORD drop_effect =
          item.file_copy_mode() == WireFileCopyMode::kCut ? DROPEFFECT_MOVE
                                                          : DROPEFFECT_COPY;
      WriteDwordFormat(L"Preferred DropEffect", drop_effect);
    }
  }

  // 8. Color
  if (const int64_t* color_val = item.color_value()) {
    UINT cf_color = RegisterClipboardFormatW(L"application/x-color");
    if (cf_color != 0) {
      WriteGlobalBytes(cf_color, color_val, sizeof(int64_t));
    }
  }

  // 9. Custom Formats
  if (const ::flutter::EncodableList* custom_list = item.custom_formats()) {
    for (const auto& entry_val : *custom_list) {
      const auto* entry_custom =
          std::get_if<flutter::CustomEncodableValue>(&entry_val);
      if (!entry_custom ||
          entry_custom->type() != typeid(WireCustomFormatEntry)) {
        continue;
      }
      const auto& entry =
          std::any_cast<const WireCustomFormatEntry&>(*entry_custom);
      if (!entry.format().empty()) {
        UINT cf_custom =
            RegisterClipboardFormatW(Utf8ToWide(entry.format()).c_str());
        if (cf_custom != 0) {
          WriteGlobalBytes(cf_custom, entry.data().data(), entry.data().size());
        }
      }
    }
  }

  // 10. Privacy & Cloud Clipboard Exclusion Flags (Windows 10/11)
  if (is_sensitive) {
    WriteDwordFormat(L"ExcludeClipboardContentFromMonitorProcessing", 0);
    WriteDwordFormat(L"CanIncludeInClipboardHistory", 0);
    WriteDwordFormat(L"CanUploadToCloudClipboard", 0);
  } else {
    if (is_transient) {
      WriteDwordFormat(L"CanIncludeInClipboardHistory", 0);
    }
    if (local_only) {
      WriteDwordFormat(L"CanUploadToCloudClipboard", 0);
    }
  }

  return true;
}

}  // namespace xue_hua_navite_clipboard
