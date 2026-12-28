/*
 * Deskflow-Pro — Win32 clipboard CF_DIB / CF_BITMAP (MSDN, Chromium clipboard_win.cc)
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include <string>

#include <Windows.h>

namespace deskflow::winClipboard {

int dibColorTableEntries(const BITMAPINFOHEADER &header);

const void *dibPixelBits(const BITMAPINFO *bitmap);

//! Render source DIB bits into a top-down 32bpp BI_RGB DIB (header + pixels).
bool normalizeClipboardDibToTopDown32bpp(const BITMAPINFO *bitmap, const void *srcBits, std::string &out);

bool readHBitmapAsTopDown32bppDib(HBITMAP hbmp, std::string &out);

} // namespace deskflow::winClipboard