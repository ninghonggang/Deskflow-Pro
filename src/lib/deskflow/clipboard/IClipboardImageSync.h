/*
 * Deskflow-Pro — eager image clipboard port (Phase 1: independent from text)
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 *
 * Handles Bitmap / PNG / JPEG / GIF / SVG / WebP / TIFF only.
 * Must not delegate to INonFileClipboardSync or marshal Text/HTML/RTF.
 */

#pragma once

#include "deskflow/ClipboardTypes.h"

#include <cstddef>

class BaseClientProxy;
class IClipboard;

namespace deskflow::clipboard {

class IClipboardImageSync
{
public:
  virtual ~IClipboardImageSync() = default;
  virtual void pushToActive(
      BaseClientProxy *activeClient, ClipboardID id, const IClipboard &clipboard, std::size_t maximumSizeKb
  ) const = 0;
};

[[nodiscard]] const IClipboardImageSync &defaultClipboardImageSync();

} // namespace deskflow::clipboard