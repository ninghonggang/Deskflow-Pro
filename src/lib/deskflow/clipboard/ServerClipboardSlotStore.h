/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/Clipboard.h"
#include "deskflow/ClipboardTypes.h"
#include "deskflow/clipboard/ClipboardOwnership.h"
#include "deskflow/clipboard/IClipboardHost.h"
#include "deskflow/FileDrag.h"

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
};

//! One server clipboard slot (eager cache + file-offer sidecar).
struct ServerClipboardSlotEntity {
  Clipboard m_clipboard;
  std::string m_clipboardData;
  Clipboard m_textClipboard;
  std::string m_textClipboardData;
  uint32_t m_textSeqNum = 0;
  Clipboard m_imageClipboard;
  std::string m_imageClipboardData;
  uint32_t m_imageSeqNum = 0;
  uint32_t m_fileSeqNum = 0;
  std::string m_clipboardOwner;
  uint32_t m_clipboardSeqNum = 0;
  ClipboardOwnershipOrigin m_ownershipOrigin = ClipboardOwnershipOrigin::Unknown;
  ClipboardPathResolution m_pathResolution = ClipboardPathResolution::Ready;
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