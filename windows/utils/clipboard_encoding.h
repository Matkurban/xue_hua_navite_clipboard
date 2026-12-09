#ifndef FLUTTER_PLUGIN_XUE_HUA_NAVITE_CLIPBOARD_CLIPBOARD_ENCODING_H_
#define FLUTTER_PLUGIN_XUE_HUA_NAVITE_CLIPBOARD_CLIPBOARD_ENCODING_H_

#include <windows.h>

#include <cstddef>
#include <string>

namespace xue_hua_navite_clipboard {

std::wstring Utf8ToWide(const std::string& utf8);
std::string WideToUtf8(const std::wstring& wide);
std::string BuildCfHtmlPayload(const std::string& fragment);
std::string ParseCfHtmlPayload(const std::string& raw);
bool WriteGlobalBytes(UINT format, const void* data, size_t size);
bool WriteDwordFormat(const wchar_t* format_name, DWORD value);

}  // namespace xue_hua_navite_clipboard

#endif  // FLUTTER_PLUGIN_XUE_HUA_NAVITE_CLIPBOARD_CLIPBOARD_ENCODING_H_
