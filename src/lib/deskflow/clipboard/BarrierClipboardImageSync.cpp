/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/clipboard/BarrierClipboardImageSync.h"

#include "deskflow/Clipboard.h"
#include "deskflow/clipboard/ClipboardEagerLanes.h"
#include "server/BaseClientProxy.h"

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
  if (activeClient == nullptr) {
    return;
  }
  Clipboard imageOnly;
  if (!fillImageLaneView(clipboard, imageOnly)) {
    return;
  }
  const std::string data = imageOnly.marshall();
  if (data.size() <= 4 || !marshalledPayloadHasImageLane(data)) {
    return;
  }
  if (data.size() > maximumSizeKb * 1024) {
    return;
  }
  activeClient->setClipboard(id, &imageOnly);
}

} // namespace deskflow::clipboard