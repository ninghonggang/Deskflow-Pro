/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/clipboard/CapabilityFlags.h"
#include "deskflow/clipboard/ICapabilityRegistry.h"

#include <string>
#include <vector>

namespace deskflow::clipboard {

enum class ClipboardTransferLane {
  Text,
  Image,
  File,
};

struct TransferLaneDecision {
  ClipboardTransferLane lane = ClipboardTransferLane::Text;
  bool lazyFile = false;
};

class TransferPolicy
{
public:
  /** Routes clipboard work to an eager/lazy lane from capability bits (MB-CL5). */
  [[nodiscard]] static TransferLaneDecision decide(
      const ICapabilityRegistry &registry, const std::vector<std::string> &peerNames, bool isFilePayload
  );
  //! Primary may read paths; every listed peer speaks protocol lazy file clip.
  static bool effectiveLazyFileClipboard(const ICapabilityRegistry &registry, const std::vector<std::string> &peerNames);

  //! Client-side lazy read when connected to a 1.9+ server (no peer registry).
  static bool clientEffectiveLazyFileClipboard(bool serverSupportsLazyFile, CapabilitySet localFileCapabilities);

  static bool peerSupportsLazyFileProtocol(const ICapabilityRegistry &registry, const std::string &peerName);

  static CapabilitySet peerCapsFromLegacyFileClipboardSupported(bool fileClipboardSupported);

  static bool primarySupportsLazyOffers(const ICapabilityRegistry &registry);
};

} // namespace deskflow::clipboard