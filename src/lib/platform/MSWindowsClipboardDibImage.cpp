/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "platform/MSWindowsClipboardDibImage.h"

#include "base/Log.h"

#include <cstring>

namespace deskflow::winClipboard {

int dibColorTableEntries(const BITMAPINFOHEADER &header)
{
  switch (header.biBitCount) {
  case 1:
  case 4:
  case 8:
    return header.biClrUsed != 0 ? static_cast<int>(header.biClrUsed) : (1 << header.biBitCount);
  case 16:
  case 32:
    if (header.biCompression == BI_BITFIELDS) {
      return 3;
    }
    return 0;
  default:
    return 0;
  }
}

const void *dibPixelBits(const BITMAPINFO *bitmap)
{
  if (bitmap == nullptr) {
    return nullptr;
  }
  const auto *base = reinterpret_cast<const char *>(bitmap);
  return base + bitmap->bmiHeader.biSize + dibColorTableEntries(bitmap->bmiHeader) * sizeof(RGBQUAD);
}

bool normalizeClipboardDibToTopDown32bpp(
    const BITMAPINFO *bitmap, const void *srcBits, std::string &out
)
{
  if (bitmap == nullptr || srcBits == nullptr) {
    return false;
  }
  const LONG width = bitmap->bmiHeader.biWidth;
  const LONG absHeight = bitmap->bmiHeader.biHeight < 0 ? -bitmap->bmiHeader.biHeight : bitmap->bmiHeader.biHeight;
  if (width <= 0 || absHeight <= 0) {
    return false;
  }

  BITMAPINFOHEADER info{};
  info.biSize = sizeof(BITMAPINFOHEADER);
  info.biWidth = width;
  info.biHeight = -absHeight;
  info.biPlanes = 1;
  info.biBitCount = 32;
  info.biCompression = BI_RGB;

  HDC dc = GetDC(nullptr);
  if (dc == nullptr) {
    return false;
  }
  void *raw = nullptr;
  HBITMAP dst = CreateDIBSection(dc, reinterpret_cast<BITMAPINFO *>(&info), DIB_RGB_COLORS, &raw, nullptr, 0);
  if (dst == nullptr || raw == nullptr) {
    ReleaseDC(nullptr, dc);
    return false;
  }

  HDC dstDC = CreateCompatibleDC(dc);
  HGDIOBJ old = SelectObject(dstDC, dst);
  const int lines = SetDIBitsToDevice(
      dstDC, 0, 0, width, absHeight, 0, 0, 0, absHeight, srcBits, bitmap, DIB_RGB_COLORS
  );
  SelectObject(dstDC, old);
  DeleteDC(dstDC);
  GdiFlush();

  bool ok = lines != 0;
  if (ok) {
    out.assign(reinterpret_cast<const char *>(&info), sizeof(info));
    out.append(
        reinterpret_cast<const char *>(raw),
        static_cast<size_t>(width) * static_cast<size_t>(absHeight) * 4u
    );
  }

  DeleteObject(dst);
  ReleaseDC(nullptr, dc);
  return ok;
}

bool readHBitmapAsTopDown32bppDib(HBITMAP hbmp, std::string &out)
{
  if (hbmp == nullptr) {
    return false;
  }
  BITMAP bm{};
  if (GetObject(hbmp, sizeof(bm), &bm) == 0 || bm.bmWidth <= 0 || bm.bmHeight <= 0) {
    return false;
  }

  BITMAPINFOHEADER info{};
  info.biSize = sizeof(BITMAPINFOHEADER);
  info.biWidth = bm.bmWidth;
  info.biHeight = -bm.bmHeight;
  info.biPlanes = 1;
  info.biBitCount = 32;
  info.biCompression = BI_RGB;

  BITMAPINFO bi{};
  bi.bmiHeader = info;

  HDC dc = GetDC(nullptr);
  if (dc == nullptr) {
    return false;
  }
  const size_t pixelBytes = static_cast<size_t>(bm.bmWidth) * static_cast<size_t>(bm.bmHeight) * 4u;
  out.assign(sizeof(BITMAPINFOHEADER), '\0');
  out.resize(sizeof(BITMAPINFOHEADER) + pixelBytes);
  std::memcpy(out.data(), &info, sizeof(info));
  const int got = GetDIBits(
      dc, hbmp, 0, bm.bmHeight, out.data() + sizeof(BITMAPINFOHEADER), &bi, DIB_RGB_COLORS
  );
  ReleaseDC(nullptr, dc);
  if (got == 0) {
    out.clear();
    return false;
  }
  return true;
}

} // namespace deskflow::winClipboard