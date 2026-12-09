#include "imaging/clipboard_image_codec.h"

#include <objidl.h>
#include <gdiplus.h>

#include <cstring>
#include <memory>

namespace xue_hua_navite_clipboard {

namespace {

std::vector<uint8_t> SaveBitmapToPng(Gdiplus::Bitmap* bitmap) {
  std::vector<uint8_t> png_bytes;
  if (!bitmap || bitmap->GetLastStatus() != Gdiplus::Ok) return png_bytes;

  CLSID png_clsid = {0x557cf406,
                     0x1a04,
                     0x11d3,
                     {0x9a, 0x73, 0x00, 0x00, 0xf8, 0x1e, 0xf3, 0x2e}};
  IStream* stream = nullptr;
  if (CreateStreamOnHGlobal(nullptr, TRUE, &stream) != S_OK || !stream) {
    return png_bytes;
  }
  if (bitmap->Save(stream, &png_clsid, nullptr) == Gdiplus::Ok) {
    HGLOBAL hstream_mem = nullptr;
    if (GetHGlobalFromStream(stream, &hstream_mem) == S_OK && hstream_mem) {
      SIZE_T stream_size = GlobalSize(hstream_mem);
      void* stream_ptr = GlobalLock(hstream_mem);
      if (stream_ptr) {
        if (stream_size > 0) {
          const auto* sp = static_cast<const uint8_t*>(stream_ptr);
          const size_t eff = EffectivePngSize(sp, stream_size);
          png_bytes.assign(sp, sp + eff);
        }
        GlobalUnlock(hstream_mem);
      }
    }
  }
  stream->Release();
  return png_bytes;
}

size_t DibColorTableBytes(const BITMAPINFOHEADER* bih) {
  if (!bih) return 0;
  if (bih->biBitCount <= 8) {
    const DWORD colors =
        bih->biClrUsed ? bih->biClrUsed : (1u << bih->biBitCount);
    return colors * sizeof(RGBQUAD);
  }
  if (bih->biCompression == BI_BITFIELDS &&
      bih->biSize == sizeof(BITMAPINFOHEADER)) {
    return 3 * sizeof(DWORD);
  }
  return 0;
}

}  // namespace

size_t EffectivePngSize(const uint8_t* data, size_t size) {
  if (!data || size < 8 || data[0] != 0x89 || data[1] != 'P') {
    return size;
  }
  for (size_t i = 8; i + 12 <= size; ++i) {
    if (data[i] == 0 && data[i + 1] == 0 && data[i + 2] == 0 &&
        data[i + 3] == 0 && data[i + 4] == 'I' && data[i + 5] == 'E' &&
        data[i + 6] == 'N' && data[i + 7] == 'D') {
      return i + 12;
    }
  }
  return size;
}

HGLOBAL ConvertPngToDib(const uint8_t* png_data, size_t png_size) {
  if (!png_data || png_size == 0) return nullptr;

  Gdiplus::GdiplusStartupInput gdiplusStartupInput;
  ULONG_PTR gdiplusToken = 0;
  if (Gdiplus::GdiplusStartup(&gdiplusToken, &gdiplusStartupInput, nullptr) !=
      Gdiplus::Ok) {
    return nullptr;
  }

  HGLOBAL result = nullptr;
  HGLOBAL hpng = GlobalAlloc(GMEM_MOVEABLE, png_size);
  if (hpng) {
    void* locked = GlobalLock(hpng);
    if (locked) {
      std::memcpy(locked, png_data, png_size);
      GlobalUnlock(hpng);
      IStream* stream = nullptr;
      // TRUE: stream owns and frees hpng on Release.
      if (CreateStreamOnHGlobal(hpng, TRUE, &stream) == S_OK && stream) {
        hpng = nullptr;
        std::unique_ptr<Gdiplus::Bitmap> bitmap(
            Gdiplus::Bitmap::FromStream(stream));
        stream->Release();

        if (bitmap && bitmap->GetLastStatus() == Gdiplus::Ok) {
          const UINT width = bitmap->GetWidth();
          const UINT height = bitmap->GetHeight();
          if (width > 0 && height > 0) {
            Gdiplus::Bitmap converted(width, height, PixelFormat32bppARGB);
            {
              Gdiplus::Graphics graphics(&converted);
              graphics.DrawImage(bitmap.get(), 0, 0,
                                 static_cast<INT>(width),
                                 static_cast<INT>(height));
            }

            Gdiplus::BitmapData data = {};
            Gdiplus::Rect rect(0, 0, static_cast<INT>(width),
                               static_cast<INT>(height));
            if (converted.LockBits(&rect, Gdiplus::ImageLockModeRead,
                                   PixelFormat32bppARGB, &data) ==
                Gdiplus::Ok) {
              const size_t row_bytes =
                  ((static_cast<size_t>(width) * 4u + 3u) / 4u) * 4u;
              const size_t image_size = row_bytes * height;
              const size_t total = sizeof(BITMAPINFOHEADER) + image_size;
              HGLOBAL hdib = GlobalAlloc(GMEM_MOVEABLE | GMEM_ZEROINIT, total);
              if (hdib) {
                auto* bih = static_cast<BITMAPINFOHEADER*>(GlobalLock(hdib));
                if (bih) {
                  bih->biSize = sizeof(BITMAPINFOHEADER);
                  bih->biWidth = static_cast<LONG>(width);
                  // Negative height => top-down DIB matching GDI+ scan order.
                  bih->biHeight = -static_cast<LONG>(height);
                  bih->biPlanes = 1;
                  bih->biBitCount = 32;
                  bih->biCompression = BI_RGB;
                  bih->biSizeImage = static_cast<DWORD>(image_size);

                  auto* dest = reinterpret_cast<uint8_t*>(bih + 1);
                  const auto* src = static_cast<const uint8_t*>(data.Scan0);
                  for (UINT y = 0; y < height; ++y) {
                    std::memcpy(
                        dest + y * row_bytes,
                        src + static_cast<size_t>(y) *
                                  static_cast<size_t>(
                                      data.Stride < 0 ? -data.Stride
                                                      : data.Stride),
                        static_cast<size_t>(width) * 4u);
                  }
                  GlobalUnlock(hdib);
                  result = hdib;
                } else {
                  GlobalFree(hdib);
                }
              }
              converted.UnlockBits(&data);
            }
          }
        }
      } else if (hpng) {
        GlobalFree(hpng);
        hpng = nullptr;
      }
    } else {
      GlobalFree(hpng);
    }
  }

  Gdiplus::GdiplusShutdown(gdiplusToken);
  return result;
}

std::vector<uint8_t> ConvertHBitmapToPng(HBITMAP hbmp) {
  std::vector<uint8_t> png_bytes;
  if (!hbmp) return png_bytes;

  BITMAP bm = {};
  if (GetObject(hbmp, sizeof(bm), &bm) == 0 || bm.bmWidth <= 0 ||
      bm.bmHeight <= 0) {
    return png_bytes;
  }
  if (bm.bmWidth > 16384 || bm.bmHeight > 16384) {
    return png_bytes;
  }

  const int width = bm.bmWidth;
  const int height = bm.bmHeight;
  const size_t stride = static_cast<size_t>(width) * 4u;
  const size_t pixel_bytes = stride * static_cast<size_t>(height);

  BITMAPINFO bmi = {};
  bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
  bmi.bmiHeader.biWidth = width;
  bmi.bmiHeader.biHeight = -height;  // top-down
  bmi.bmiHeader.biPlanes = 1;
  bmi.bmiHeader.biBitCount = 32;
  bmi.bmiHeader.biCompression = BI_RGB;
  bmi.bmiHeader.biSizeImage = static_cast<DWORD>(pixel_bytes);

  HDC screen_dc = GetDC(nullptr);
  if (!screen_dc) return png_bytes;

  void* section_bits = nullptr;
  HBITMAP section = CreateDIBSection(screen_dc, &bmi, DIB_RGB_COLORS,
                                     &section_bits, nullptr, 0);
  if (!section || !section_bits) {
    if (section) DeleteObject(section);
    ReleaseDC(nullptr, screen_dc);
    return png_bytes;
  }

  HDC src_dc = CreateCompatibleDC(screen_dc);
  HDC dst_dc = CreateCompatibleDC(screen_dc);
  bool blt_ok = false;
  if (src_dc && dst_dc) {
    HGDIOBJ old_src = SelectObject(src_dc, hbmp);
    HGDIOBJ old_dst = SelectObject(dst_dc, section);
    blt_ok = BitBlt(dst_dc, 0, 0, width, height, src_dc, 0, 0, SRCCOPY) != 0;
    SelectObject(src_dc, old_src);
    SelectObject(dst_dc, old_dst);
  }
  if (src_dc) DeleteDC(src_dc);
  if (dst_dc) DeleteDC(dst_dc);
  ReleaseDC(nullptr, screen_dc);

  if (!blt_ok) {
    DeleteObject(section);
    return png_bytes;
  }

  std::vector<uint8_t> pixels(
      static_cast<const uint8_t*>(section_bits),
      static_cast<const uint8_t*>(section_bits) + pixel_bytes);
  DeleteObject(section);

  // Win32 PrintScreen / CF_BITMAP 32bpp BI_RGB bitmaps commonly leave all
  // alpha bytes as 0x00. Treat all-zero alpha as opaque RGB so PNG encoding
  // does not produce a completely transparent image.
  bool has_non_zero_alpha = false;
  for (size_t i = 3; i < pixels.size(); i += 4) {
    if (pixels[i] != 0) {
      has_non_zero_alpha = true;
      break;
    }
  }
  const Gdiplus::PixelFormat pixel_format =
      has_non_zero_alpha ? PixelFormat32bppARGB : PixelFormat32bppRGB;

  Gdiplus::GdiplusStartupInput gdiplusStartupInput;
  ULONG_PTR gdiplusToken = 0;
  if (Gdiplus::GdiplusStartup(&gdiplusToken, &gdiplusStartupInput, nullptr) !=
      Gdiplus::Ok) {
    return png_bytes;
  }

  {
    Gdiplus::Bitmap bitmap(width, height, static_cast<INT>(stride),
                           pixel_format, pixels.data());
    if (bitmap.GetLastStatus() == Gdiplus::Ok) {
      png_bytes = SaveBitmapToPng(&bitmap);
    }
  }

  Gdiplus::GdiplusShutdown(gdiplusToken);
  return png_bytes;
}

std::vector<uint8_t> ConvertDibToPng(HGLOBAL hdib) {
  std::vector<uint8_t> png_bytes;
  if (!hdib) return png_bytes;

  const SIZE_T total_size = GlobalSize(hdib);
  void* dib_ptr = GlobalLock(hdib);
  if (!dib_ptr || total_size < sizeof(BITMAPINFOHEADER)) {
    if (dib_ptr) GlobalUnlock(hdib);
    return png_bytes;
  }

  std::vector<uint8_t> dib_copy(
      static_cast<const uint8_t*>(dib_ptr),
      static_cast<const uint8_t*>(dib_ptr) + total_size);
  GlobalUnlock(hdib);

  auto* bih = reinterpret_cast<BITMAPINFOHEADER*>(dib_copy.data());
  if (bih->biSize < sizeof(BITMAPINFOHEADER) || bih->biSize > dib_copy.size() ||
      bih->biWidth <= 0 || bih->biHeight == 0 || bih->biPlanes != 1) {
    return png_bytes;
  }

  const LONG abs_h = bih->biHeight < 0 ? -bih->biHeight : bih->biHeight;
  if (bih->biWidth > 16384 || abs_h > 16384) {
    return png_bytes;
  }

  const size_t color_table = DibColorTableBytes(bih);
  const size_t bits_offset = static_cast<size_t>(bih->biSize) + color_table;
  if (bits_offset >= dib_copy.size()) {
    return png_bytes;
  }
  void* bits = dib_copy.data() + bits_offset;
  auto* bmi = reinterpret_cast<BITMAPINFO*>(dib_copy.data());

  HDC hdc = GetDC(nullptr);
  if (!hdc) return png_bytes;

  HBITMAP hbmp =
      CreateDIBitmap(hdc, bih, CBM_INIT, bits, bmi, DIB_RGB_COLORS);

  if (!hbmp) {
    const int width = static_cast<int>(bih->biWidth);
    const int height = static_cast<int>(abs_h);
    HDC mem_dc = CreateCompatibleDC(hdc);
    if (mem_dc) {
      hbmp = CreateCompatibleBitmap(hdc, width, height);
      if (hbmp) {
        HGDIOBJ old = SelectObject(mem_dc, hbmp);
        const int copied =
            SetDIBits(mem_dc, hbmp, 0, height, bits, bmi, DIB_RGB_COLORS);
        SelectObject(mem_dc, old);
        if (copied == 0) {
          DeleteObject(hbmp);
          hbmp = nullptr;
        }
      }
      DeleteDC(mem_dc);
    }
  }

  ReleaseDC(nullptr, hdc);

  if (!hbmp) {
    return png_bytes;
  }

  png_bytes = ConvertHBitmapToPng(hbmp);
  DeleteObject(hbmp);
  return png_bytes;
}

}  // namespace xue_hua_navite_clipboard
