/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/clipboard/BarrierClipboardTextSync.h"

#include "deskflow/Clipboard.h"
#include "deskflow/clipboard/ClipboardEagerLanes.h"
#include "server/BaseClientProxy.h"

namespace deskflow::clipboard {

const INonFileClipboardSync &defaultNonFileClipboardSync()
{
  static BarrierClipboardTextSync sync;
  return sync;
}

void BarrierClipboardTextSync::pushToActive(
    BaseClientProxy *activeClient, ClipboardID id, const IClipboard &clipboard, std::size_t maximumSizeKb
) const
{
  if (activeClient == nullptr) {
    return;
  }
  Clipboard textOnly;
  if (!fillTextLaneView(clipboard, textOnly)) {
    return;
  }
  const std::string data = textOnly.marshall();
  if (data.size() <= 4 || !marshalledPayloadHasTextLane(data)) {
    return;
  }
  if (data.size() > maximumSizeKb * 1024) {
    return;
  }
  activeClient->setClipboard(id, &textOnly);
}

} // namespace deskflow::clipboard