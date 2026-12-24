/*
 * Deskflow-Pro — clipboard ownership state machine (Phase 1.2)
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include <cstdint>
#include <string>

class BaseClientProxy;

namespace deskflow::clipboard {

enum class ClipboardOwnershipOrigin : uint8_t {
  Unknown = 0,
  LocalUserCopy,
  RemoteOfferInstall,
  RemoteGrab,
};

enum class ClipboardPathResolution : uint8_t {
  Ready = 0,
  NeedsResolution,
};

struct ClipboardOwnership {
  std::string ownerPeerId;
  uint32_t seq = 0;
  ClipboardOwnershipOrigin origin = ClipboardOwnershipOrigin::Unknown;
};

//! Wire echo after COFR install: same peer grabs with stale seq while offer is still authoritative.
bool shouldIgnoreFileOfferEchoGrab(
    BaseClientProxy *grabber, BaseClientProxy *primary, BaseClientProxy *fileOfferSentTo, bool fileOfferActive,
    uint32_t fileOfferSentSeq, uint32_t clipboardSeqNum, uint32_t grabSeq, ClipboardOwnershipOrigin origin
);

} // namespace deskflow::clipboard