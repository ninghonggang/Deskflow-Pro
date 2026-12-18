/*
 * Deskflow-Pro — Clipboard image/bitmap sync port (separate from text and file lazy)
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include <string>
#include <vector>

namespace deskflow::clipboard {

class IClipboardImageSync
{
public:
  virtual ~IClipboardImageSync() = default;

  [[nodiscard]] virtual bool supportsImageFormats() const = 0;
  virtual void onLocalImageChanged(const std::vector<std::string> &formatMimeTypes) = 0;
  virtual void applyRemoteImage(const std::string &formatMime, const std::string &payload) = 0;
};

} // namespace deskflow::clipboard