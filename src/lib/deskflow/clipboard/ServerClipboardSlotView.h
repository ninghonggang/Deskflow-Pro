/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/Clipboard.h"
#include "deskflow/ClipboardTypes.h"
#include "deskflow/FileDrag.h"
#include "deskflow/clipboard/ClipboardOwnership.h"

#include <string>
#include <vector>

class BaseClientProxy;
class Clipboard;

namespace deskflow::clipboard {

//! Mutable view of one server clipboard slot (file-offer fields + eager cache).
struct ServerClipboardSlot {
  Clipboard &clipboard;
  std::string &clipboardData;
  Clipboard &textClipboard;
  Clipboard &imageClipboard;
  std::string &clipboardOwner;
  uint32_t &clipboardSeqNum;
  uint32_t &fileSeqNum;
  bool &fileOfferActive;
  bool &fileOfferMeshOutboundRelay;
  std::string &fileOfferDescriptor;
  deskflow::filedrag::Manifest &fileOfferManifest;
  std::vector<std::string> &fileOfferPaths;
  std::vector<std::string> &fileOfferItemNames;
  BaseClientProxy *&fileOfferSentTo;
  uint32_t &fileOfferSentSeq;
  ClipboardOwnershipOrigin &ownershipOrigin;
  ClipboardPathResolution &pathResolution;
};

} // namespace deskflow::clipboard