/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2012 - 2016 Synergy App Ltd
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-FileCopyrightText: (C) 2004 Chris Schoeneman
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "platform/MSWindowsClipboardBitmapConverter.h"

#include "base/Log.h"
#include "platform/ClipboardImage.h"
#include "platform/MSWindowsClipboardDibImage.h"

#include <QByteArray>

#include <QtEndian>

#include <cstdlib>
#include <limits>

namespace {
bool normaliseMalformedMacDib(const std::string &data, std::string &normalisedData)
{
  if (data.size() < sizeof(BITMAPINFOHEADER)) {
    return false;
  }

  const auto *header = reinterpret_cast<const BITMAPINFOHEADER *>(data.data());
  if (header->biWidth <= 0) {
    return false;
  }

  const auto width = static_cast<size_t>(header->biWidth);
  const auto height = static_cast<size_t>(std::abs(static_cast<int64_t>(header->biHeight)));
  if (height == 0 || width > (std::numeric_limits<size_t>::max() - sizeof(BITMAPINFOHEADER)) / 4 / height) {
    return false;
  }
  const auto expectedSize = sizeof(BITMAPINFOHEADER) + width * height * 4;

  if (header->biSize <= sizeof(BITMAPINFOHEADER) || header->biPlanes != 1 || header->biBitCount != 32 ||
      header->biCompression != BI_BITFIELDS || expectedSize != data.size()) {
    return false;
  }

  normalisedData = data.substr(0, sizeof(BITMAPINFOHEADER));
  qToLittleEndian<quint32>(sizeof(BITMAPINFOHEADER), reinterpret_cast<quint8 *>(&normalisedData[0]));
  qToLittleEndian<quint32>(BI_RGB, reinterpret_cast<quint8 *>(&normalisedData[0]) + 16);
  normalisedData += data.substr(sizeof(BITMAPINFOHEADER));
  LOG_INFO("normalised malformed macOS clipboard image to BI_RGB");
  return true;
}
} // namespace

IClipboard::Format MSWindowsClipboardBitmapConverter::getFormat() const
{
  return IClipboard::Format::Bitmap;
}

UINT MSWindowsClipboardBitmapConverter::getWin32Format() const
{
  return CF_DIB;
}

HANDLE
MSWindowsClipboardBitmapConverter::fromIClipboard(const std::string &data) const
{
  std::string normalisedData;
  const auto *clipboardData = &data;
  if (normaliseMalformedMacDib(data, normalisedData)) {
    clipboardData = &normalisedData;
  }

  HGLOBAL gData = GlobalAlloc(GMEM_MOVEABLE | GMEM_DDESHARE, clipboardData->size());
  if (gData != nullptr) {
    char *dst = (char *)GlobalLock(gData);
    if (dst != nullptr) {
      memcpy(dst, clipboardData->data(), clipboardData->size());
      GlobalUnlock(gData);
    } else {
      GlobalFree(gData);
      gData = nullptr;
    }
  }

  return gData;
}

std::string MSWindowsClipboardBitmapConverter::toIClipboard(HANDLE data) const
{
  LPVOID src = GlobalLock(data);
  if (src == nullptr) {
    return std::string();
  }
  const uint32_t srcSize = static_cast<uint32_t>(GlobalSize(data));
  const QByteArray dibBytes(static_cast<const char *>(src), static_cast<qsizetype>(srcSize));
  const QByteArray clipped = deskflow::ClipboardImage::clipDibPayload(dibBytes);

  const BITMAPINFO *bitmap = static_cast<const BITMAPINFO *>(clipped.isEmpty() ? src : clipped.constData());
  const LONG w = bitmap->bmiHeader.biWidth;
  const LONG h = bitmap->bmiHeader.biHeight;
  const LONG absHeight = (h < 0) ? -h : h;
  LOG(
      (CLOG_INFO "bitmap: %dx%d %d", w, absHeight,
       (int)bitmap->bmiHeader.biBitCount)
  );
  if (clipped.isEmpty() && dibBytes.size() >= static_cast<qsizetype>(sizeof(BITMAPINFOHEADER))) {
    LOG_WARN("clipboard bitmap: CF_DIB payload failed dib validation (%u bytes)", srcSize);
  }

  const void *srcBits = deskflow::winClipboard::dibPixelBits(bitmap);
  std::string image;
  if (!deskflow::winClipboard::normalizeClipboardDibToTopDown32bpp(bitmap, srcBits, image)) {
    LOG_WARN("clipboard bitmap: GDI normalize failed (depth=%d comp=%d)", bitmap->bmiHeader.biBitCount,
             bitmap->bmiHeader.biCompression);
    GlobalUnlock(data);
    return {};
  }

  GlobalUnlock(data);
  return image;
}