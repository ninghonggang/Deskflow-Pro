/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include <string>

using HBITMAP = struct HBITMAP__ *;

namespace deskflow::winClipboard {

bool readHBitmapAsTopDown32bppDib(HBITMAP hbmp, std::string &out);

} // namespace deskflow::winClipboard