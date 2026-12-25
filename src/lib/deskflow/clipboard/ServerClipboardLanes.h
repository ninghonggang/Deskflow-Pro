/*
 * Deskflow-Pro — server-side three-way clipboard slot model (§3.4.1)
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/Clipboard.h"
#include "deskflow/clipboard/ClipboardOwnership.h"
#include "deskflow/FileDrag.h"

#include <cstdint>
#include <string>
#include <vector>

class BaseClientProxy;

namespace deskflow::clipboard {

//! Metadata of a file clipboard offer (protocol 1.9): no file contents on the wire.
struct ClipboardFileOffer {
  bool m_active = false;
  //! Offer arrived on mesh-outbound TLS; fetch must use that core, not inbound client proxy.
  bool m_meshOutboundRelay = false;
  std::string m_descriptor;
  deskflow::filedrag::Manifest m_manifest;
  std::vector<std::string> m_paths;
  std::vector<std::string> m_itemNames;
};

//! Barrier protocol aggregate (peer get/set, grab seq) — not used for eager push to active.
struct ServerBarrierClipboardCache {
  Clipboard m_clipboard;
  std::string m_marshalledData;
  uint32_t m_seqNum = 0;
};

//! Text/HTML/RTF eager lane (independent seq + marshall cache).
struct ServerTextClipboardLane {
  Clipboard m_clipboard;
  std::string m_marshalledData;
  uint32_t m_seqNum = 0;
};

//! Image eager lane (independent seq + marshall cache).
struct ServerImageClipboardLane {
  Clipboard m_clipboard;
  std::string m_marshalledData;
  uint32_t m_seqNum = 0;
};

//! File lazy/promise lane (offer sidecar + file seq).
struct ServerFileClipboardLane {
  uint32_t m_seqNum = 0;
  ClipboardFileOffer m_offer;
  BaseClientProxy *m_offerSentTo = nullptr;
  uint32_t m_offerSentSeq = 0;
};

//! One server clipboard id: three physical lanes + barrier cache + ownership.
struct ServerClipboardSlotEntity {
  ServerBarrierClipboardCache m_barrier;
  ServerTextClipboardLane m_text;
  ServerImageClipboardLane m_image;
  ServerFileClipboardLane m_file;
  std::string m_clipboardOwner;
  ClipboardOwnershipOrigin m_ownershipOrigin = ClipboardOwnershipOrigin::Unknown;
  ClipboardPathResolution m_pathResolution = ClipboardPathResolution::Ready;
};

} // namespace deskflow::clipboard