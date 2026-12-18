/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/clipboard/BarrierClipboardImageSync.h"

#include "deskflow/clipboard/BarrierClipboardTextSync.h"

namespace deskflow::clipboard {

const IClipboardImageSync &defaultClipboardImageSync()
{
  static BarrierClipboardImageSync sync;
  return sync;
}

void BarrierClipboardImageSync::pushToActive(
    BaseClientProxy *activeClient, ClipboardID id, const IClipboard &clipboard, std::size_t maximumSizeKb
) const
{
  defaultNonFileClipboardSync().pushToActive(activeClient, id, clipboard, maximumSizeKb);
}

} // namespace deskflow::clipboard