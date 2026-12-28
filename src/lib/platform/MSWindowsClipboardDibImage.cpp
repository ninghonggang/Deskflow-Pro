/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "platform/MSWindowsClipboardDibImage.h"

#include "base/Log.h"

#include <cstring>

#include <windows.h>

namespace deskflow::winClipboard {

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