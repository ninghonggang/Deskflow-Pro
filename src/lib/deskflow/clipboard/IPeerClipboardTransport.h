/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/ClipboardTypes.h"

#include <cstdint>
#include <string>
#include <vector>

class BaseClientProxy;
class Clipboard;

namespace deskflow {
class IStream;
}

namespace deskflow::clipboard {

class IPeerClipboardTransport
{
public:
  virtual ~IPeerClipboardTransport() = default;
  virtual bool peerGetClipboard(const BaseClientProxy *peer, ClipboardID id, Clipboard *out) = 0;
  virtual void peerSetClipboard(BaseClientProxy *peer, ClipboardID id, Clipboard *data) = 0;
  virtual void peerSendFileClipboardOffer(
      BaseClientProxy *peer, ClipboardID id, uint32_t seq, const std::string &descriptor
  ) = 0;
  virtual void peerSendFileClipboardCancel(BaseClientProxy *peer, ClipboardID id, uint32_t seq, uint8_t reasonByte) = 0;
  virtual void requestFileClipboardFetch(BaseClientProxy *owner, ClipboardID id, uint32_t seq) = 0;
  virtual void sendFileClipboardCancelToOwner(
      BaseClientProxy *owner, ClipboardID id, uint32_t seq, uint8_t reasonByte
  ) = 0;
  virtual std::vector<std::string> fetchMeshOutboundRelayedFilePaths(ClipboardID id, uint32_t seq, int itemIndex) = 0;
  virtual deskflow::IStream *peerStream(BaseClientProxy *peer) = 0;
};

} // namespace deskflow::clipboard