/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/clipboard/ClipboardOwnership.h"

namespace deskflow::clipboard {

bool shouldIgnoreFileOfferEchoGrab(
    BaseClientProxy *grabber, BaseClientProxy *primary, BaseClientProxy *fileOfferSentTo, bool fileOfferActive,
    uint32_t fileOfferSentSeq, uint32_t clipboardSeqNum, uint32_t grabSeq, ClipboardOwnershipOrigin origin
)
{
  if (grabber == nullptr || primary == nullptr || grabber == primary) {
    return false;
  }
  if (!fileOfferActive || fileOfferSentTo != grabber) {
    return false;
  }
  if (origin != ClipboardOwnershipOrigin::RemoteOfferInstall) {
    return false;
  }
  return fileOfferSentSeq == clipboardSeqNum && grabSeq <= clipboardSeqNum;
}

} // namespace deskflow::clipboard