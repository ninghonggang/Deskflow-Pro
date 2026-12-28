/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "platform/MSWindowsClipboardHBitmapConverter.h"

#include "base/Log.h"
#include "platform/MSWindowsClipboardDibImage.h"

IClipboard::Format MSWindowsClipboardHBitmapConverter::getFormat() const
{
  return IClipboard::Format::Bitmap;
}

UINT MSWindowsClipboardHBitmapConverter::getWin32Format() const
{
  return CF_BITMAP;
}

HANDLE MSWindowsClipboardHBitmapConverter::fromIClipboard(const std::string &) const
{
  return nullptr;
}

std::string MSWindowsClipboardHBitmapConverter::toIClipboard(HANDLE data) const
{
  const auto hbmp = static_cast<HBITMAP>(data);
  std::string image;
  if (!deskflow::winClipboard::readHBitmapAsTopDown32bppDib(hbmp, image)) {
    LOG_WARN("clipboard bitmap: CF_BITMAP GetDIBits failed");
    return {};
  }
  LOG_INFO("clipboard image: sync via CF_BITMAP (GDI %zd bytes)", image.size());
  return image;
}