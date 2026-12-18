/*
 * Deskflow-Pro — Barrier marshalled clipboard (text + bitmap in one blob)
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/clipboard/IClipboardImageSync.h"

namespace deskflow::clipboard {

class BarrierClipboardImageSync final : public IClipboardImageSync
{
public:
  void pushToActive(
      BaseClientProxy *activeClient, ClipboardID id, const IClipboard &clipboard, std::size_t maximumSizeKb
  ) const override;
};

[[nodiscard]] const IClipboardImageSync &defaultClipboardImageSync();

} // namespace deskflow::clipboard