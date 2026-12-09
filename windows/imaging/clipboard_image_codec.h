#ifndef FLUTTER_PLUGIN_XUE_HUA_NAVITE_CLIPBOARD_CLIPBOARD_IMAGE_CODEC_H_
#define FLUTTER_PLUGIN_XUE_HUA_NAVITE_CLIPBOARD_CLIPBOARD_IMAGE_CODEC_H_

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <vector>

namespace xue_hua_navite_clipboard {

size_t EffectivePngSize(const uint8_t* data, size_t size);
HGLOBAL ConvertPngToDib(const uint8_t* png_data, size_t png_size);
std::vector<uint8_t> ConvertHBitmapToPng(HBITMAP hbmp);
std::vector<uint8_t> ConvertDibToPng(HGLOBAL hdib);

}  // namespace xue_hua_navite_clipboard

#endif  // FLUTTER_PLUGIN_XUE_HUA_NAVITE_CLIPBOARD_CLIPBOARD_IMAGE_CODEC_H_
