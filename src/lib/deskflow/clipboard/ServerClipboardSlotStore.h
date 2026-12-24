/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/Clipboard.h"
#include "deskflow/ClipboardTypes.h"
#include "deskflow/clipboard/IClipboardHost.h"
#include "deskflow/FileDrag.h"

#include <chrono>
#include <string>
#include <vector>

class BaseClientProxy;

namespace deskflow::clipboard {

//! Metadata of a file clipboard offer (protocol 1.9): no file contents.
struct ClipboardFileOffer {
  bool m_active = false;
  //! Offer arrived on mesh-outbound TLS; fetch must use that core, not inbound client proxy.
  bool m_meshOutboundRelay = false;
  std::string m_descriptor;
  deskflow::filedrag::Manifest m_manifest;
  std::vector<std::string> m_paths;
  std::vector<std::string> m_itemNames;
  std::chrono::steady_clock::time_point m_offerSentAt{};
  bool m_offerSentAtSet = false;
};

//! One server clipboard slot (eager cache + file-offer sidecar).
struct ServerClipboardSlotEntity {
  Clipboard m_clipboard;
  std::string m_clipboardData;
  std::string m_clipboardOwner;
  uint32_t m_clipboardSeqNum = 0;
  ClipboardFileOffer m_fileOffer;
  BaseClientProxy *m_fileOfferSentTo = nullptr;
  uint32_t m_fileOfferSentSeq = 0;
};

//! Owns per-clipboard slot state for `Server` (WP-4b aggregate).
class ServerClipboardSlotStore
{
public:
  ServerClipboardSlotEntity &slot(ClipboardID id);
  const ServerClipboardSlotEntity &slot(ClipboardID id) const;

  static ServerClipboardSlot asMutableView(ServerClipboardSlotEntity &entity);
  void clearFileOffer(ClipboardID id);

private:
  ServerClipboardSlotEntity m_slots[kClipboardEnd]{};
};

} // namespace deskflow::clipboard