#include "handlers/clipboard_metadata_handler.h"

#include <string>

#include "utils/clipboard_encoding.h"
#include "utils/scoped_clipboard.h"

namespace xue_hua_navite_clipboard {

WireClipboardMetadata ClipboardMetadataHandler::GetMetadata(
    HWND target_window) {
  DWORD seq = GetClipboardSequenceNumber();
  ScopedClipboard clip(target_window);

  ::flutter::EncodableList raw_formats;
  bool has_text = IsClipboardFormatAvailable(CF_UNICODETEXT) != FALSE;
  UINT cf_html = RegisterClipboardFormatW(L"HTML Format");
  bool has_html = cf_html != 0 && IsClipboardFormatAvailable(cf_html);
  UINT cf_rtf = RegisterClipboardFormatW(L"Rich Text Format");
  bool has_rtf = cf_rtf != 0 && IsClipboardFormatAvailable(cf_rtf);
  UINT cf_md = RegisterClipboardFormatW(L"text/markdown");
  bool has_md = cf_md != 0 && IsClipboardFormatAvailable(cf_md);
  UINT cf_url = RegisterClipboardFormatW(L"UniformResourceLocatorW");
  bool has_uri = cf_url != 0 && IsClipboardFormatAvailable(cf_url);
  UINT cf_png = RegisterClipboardFormatW(L"PNG");
  UINT cf_mime_png_meta = RegisterClipboardFormatW(L"image/png");
  bool has_image =
      (cf_png != 0 && IsClipboardFormatAvailable(cf_png)) ||
      (cf_mime_png_meta != 0 &&
       IsClipboardFormatAvailable(cf_mime_png_meta)) ||
      IsClipboardFormatAvailable(CF_DIB) ||
      IsClipboardFormatAvailable(CF_DIBV5) ||
      IsClipboardFormatAvailable(CF_BITMAP);
  bool has_files = IsClipboardFormatAvailable(CF_HDROP) != FALSE;
  UINT cf_color = RegisterClipboardFormatW(L"application/x-color");
  bool has_color = cf_color != 0 && IsClipboardFormatAvailable(cf_color);

  if (clip.IsOpen()) {
    UINT fmt = 0;
    wchar_t name_buf[256];
    while ((fmt = EnumClipboardFormats(fmt)) != 0) {
      int len = GetClipboardFormatNameW(fmt, name_buf, 256);
      if (len > 0) {
        raw_formats.push_back(::flutter::EncodableValue(
            WideToUtf8(std::wstring(name_buf, static_cast<size_t>(len)))));
      } else {
        switch (fmt) {
          case CF_UNICODETEXT:
            raw_formats.push_back(::flutter::EncodableValue("CF_UNICODETEXT"));
            break;
          case CF_BITMAP:
            raw_formats.push_back(::flutter::EncodableValue("CF_BITMAP"));
            break;
          case CF_DIB:
            raw_formats.push_back(::flutter::EncodableValue("CF_DIB"));
            break;
          case CF_DIBV5:
            raw_formats.push_back(::flutter::EncodableValue("CF_DIBV5"));
            break;
          case CF_HDROP:
            raw_formats.push_back(::flutter::EncodableValue("CF_HDROP"));
            break;
          default:
            break;
        }
      }
    }
  }

  bool any_item = has_text || has_html || has_rtf || has_md || has_uri ||
                  has_image || has_files || has_color || !raw_formats.empty();

  return WireClipboardMetadata(
      static_cast<int64_t>(seq),
      nullptr,
      any_item ? 1 : 0,
      has_text,
      has_html,
      has_rtf,
      has_md,
      has_uri,
      has_image,
      has_files,
      has_color,
      raw_formats,
      ::flutter::EncodableList());
}

}  // namespace xue_hua_navite_clipboard
