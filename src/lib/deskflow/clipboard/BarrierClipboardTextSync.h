/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/clipboard/INonFileClipboardSync.h"

namespace deskflow::clipboard {

class BarrierClipboardTextSync final : public INonFileClipboardSync
{
public:
  void pushToActive(
      BaseClientProxy *activeClient, ClipboardID id, const IClipboard &clipboard, std::size_t maximumSizeKb
  ) const override;
};

[[nodiscard]] const INonFileClipboardSync &defaultNonFileClipboardSync();

} // namespace deskflow::clipboard