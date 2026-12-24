/*
 * Deskflow-Pro — eager text clipboard sync port (Phase 1: text lane only)
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 *
 * Text + HTML + RTF only. Images use IClipboardImageSync; files use IClipboardFilePort.
 */

#pragma once

#include "deskflow/ClipboardTypes.h"

#include <cstddef>

class BaseClientProxy;
class IClipboard;

namespace deskflow::clipboard {

/** Pushes text-lane clipboard to the active client (Barrier wire). */
class INonFileClipboardSync
{
public:
  virtual ~INonFileClipboardSync() = default;
  virtual void pushToActive(
      BaseClientProxy *activeClient, ClipboardID id, const IClipboard &clipboard, std::size_t maximumSizeKb
  ) const = 0;
};

} // namespace deskflow::clipboard