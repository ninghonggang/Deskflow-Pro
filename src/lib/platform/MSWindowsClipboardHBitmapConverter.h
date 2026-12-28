/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "platform/MSWindowsClipboard.h"

//! Read CF_BITMAP via GetDIBits (MSDN); preferred over CF_DIB for some capture tools (e.g. Snipaste).
class MSWindowsClipboardHBitmapConverter : public IMSWindowsClipboardConverter
{
public:
  MSWindowsClipboardHBitmapConverter() = default;
  ~MSWindowsClipboardHBitmapConverter() override = default;

  IClipboard::Format getFormat() const override;
  UINT getWin32Format() const override;
  HANDLE fromIClipboard(const std::string &) const override;
  std::string toIClipboard(HANDLE) const override;
};