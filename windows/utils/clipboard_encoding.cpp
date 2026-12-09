#include "utils/clipboard_encoding.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace xue_hua_navite_clipboard {

std::wstring Utf8ToWide(const std::string& utf8) {
  if (utf8.empty()) return std::wstring();
  int count = MultiByteToWideChar(CP_UTF8, 0, utf8.data(),
                                  static_cast<int>(utf8.size()), nullptr, 0);
  if (count <= 0) return std::wstring();
  std::wstring wide(static_cast<size_t>(count), L'\0');
  MultiByteToWideChar(CP_UTF8, 0, utf8.data(), static_cast<int>(utf8.size()),
                      wide.data(), count);
  return wide;
}

std::string WideToUtf8(const std::wstring& wide) {
  if (wide.empty()) return std::string();
  int count = WideCharToMultiByte(CP_UTF8, 0, wide.data(),
                                  static_cast<int>(wide.size()), nullptr, 0,
                                  nullptr, nullptr);
  if (count <= 0) return std::string();
  std::string utf8(static_cast<size_t>(count), '\0');
  WideCharToMultiByte(CP_UTF8, 0, wide.data(), static_cast<int>(wide.size()),
                      utf8.data(), count, nullptr, nullptr);
  return utf8;
}

std::string BuildCfHtmlPayload(const std::string& fragment) {
  const std::string prefix =
      "<html>\r\n<body>\r\n<!--StartFragment-->";
  const std::string suffix =
      "<!--EndFragment-->\r\n</body>\r\n</html>";
  const char* header_template =
      "Version:0.9\r\n"
      "StartHTML:%010u\r\n"
      "EndHTML:%010u\r\n"
      "StartFragment:%010u\r\n"
      "EndFragment:%010u\r\n";

  char dummy_header[200];
  std::snprintf(dummy_header, sizeof(dummy_header), header_template, 0, 0, 0, 0);
  size_t header_len = std::strlen(dummy_header);
  size_t start_html = header_len;
  size_t start_fragment = start_html + prefix.size();
  size_t end_fragment = start_fragment + fragment.size();
  size_t end_html = end_fragment + suffix.size();

  char real_header[200];
  std::snprintf(real_header, sizeof(real_header), header_template,
                static_cast<unsigned int>(start_html),
                static_cast<unsigned int>(end_html),
                static_cast<unsigned int>(start_fragment),
                static_cast<unsigned int>(end_fragment));

  std::string payload(real_header);
  payload += prefix;
  payload += fragment;
  payload += suffix;
  return payload;
}

std::string ParseCfHtmlPayload(const std::string& raw) {
  auto find_offset = [&](const char* key) -> size_t {
    size_t pos = raw.find(key);
    if (pos == std::string::npos) return std::string::npos;
    pos += std::strlen(key);
    return static_cast<size_t>(std::strtoul(raw.c_str() + pos, nullptr, 10));
  };

  size_t start_frag = find_offset("StartFragment:");
  size_t end_frag = find_offset("EndFragment:");
  if (start_frag != std::string::npos && end_frag != std::string::npos &&
      end_frag > start_frag && end_frag <= raw.size()) {
    return raw.substr(start_frag, end_frag - start_frag);
  }

  size_t start_html = find_offset("StartHTML:");
  size_t end_html = find_offset("EndHTML:");
  if (start_html != std::string::npos && end_html != std::string::npos &&
      end_html > start_html && end_html <= raw.size()) {
    return raw.substr(start_html, end_html - start_html);
  }
  return raw;
}

bool WriteGlobalBytes(UINT format, const void* data, size_t size) {
  HGLOBAL hmem = GlobalAlloc(GMEM_MOVEABLE, size);
  if (!hmem) return false;
  void* ptr = GlobalLock(hmem);
  if (!ptr) {
    GlobalFree(hmem);
    return false;
  }
  std::memcpy(ptr, data, size);
  GlobalUnlock(hmem);
  if (!SetClipboardData(format, hmem)) {
    GlobalFree(hmem);
    return false;
  }
  return true;
}

bool WriteDwordFormat(const wchar_t* format_name, DWORD value) {
  UINT fmt = RegisterClipboardFormatW(format_name);
  if (fmt == 0) return false;
  return WriteGlobalBytes(fmt, &value, sizeof(DWORD));
}

}  // namespace xue_hua_navite_clipboard
