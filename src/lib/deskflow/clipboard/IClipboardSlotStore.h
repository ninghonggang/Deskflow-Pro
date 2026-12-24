/*
 * Deskflow-Pro — clipboard slot aggregate port (Phase 1.3)
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/ClipboardTypes.h"
#include "deskflow/clipboard/ServerClipboardSlotView.h"

class Clipboard;

namespace deskflow::clipboard {

class IClipboardSlotStore
{
public:
  virtual ~IClipboardSlotStore() = default;
  virtual ServerClipboardSlot clipboardSlot(ClipboardID id) = 0;
  virtual uint32_t bumpFileClipboardSeq(ClipboardID id) = 0;
  virtual void applyEagerLanesFromClipboard(ClipboardID id, const Clipboard &source) = 0;
};

} // namespace deskflow::clipboard