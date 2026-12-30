/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/clipboard/TransferPolicy.h"

namespace deskflow::clipboard {

TransferLaneDecision TransferPolicy::decide(
    const ICapabilityRegistry &registry, const std::vector<std::string> &peerNames, const bool isFilePayload
)
{
  TransferLaneDecision out;
  if (!isFilePayload) {
    return out;
  }
  out.lane = ClipboardTransferLane::File;
  out.lazyFile = effectiveLazyFileClipboard(registry, peerNames);
  return out;
}

CapabilitySet TransferPolicy::peerCapsFromLegacyFileClipboardSupported(bool fileClipboardSupported)
{
  if (!fileClipboardSupported) {
    return 0;
  }
  return kProtoFileClipLazy;
}

bool TransferPolicy::peerSupportsLazyFileProtocol(const ICapabilityRegistry &registry, const std::string &peerName)
{
  return registry.peerSupports(peerName, kProtoFileClipLazy);
}

bool TransferPolicy::primarySupportsLazyOffers(const ICapabilityRegistry &registry)
{
  return hasAll(registry.localPrimaryCapabilities(), kPlatformFileRead | kPlatformFilePromise);
}

bool TransferPolicy::effectiveLazyFileClipboard(
    const ICapabilityRegistry &registry, const std::vector<std::string> &peerNames)
{
  if (peerNames.empty()) {
    return false;
  }
  if (!primarySupportsLazyOffers(registry)) {
    return false;
  }
  for (const auto &peer : peerNames) {
    if (!peerSupportsLazyFileProtocol(registry, peer)) {
      return false;
    }
  }
  return true;
}

bool TransferPolicy::clientEffectiveLazyFileClipboard(bool serverSupportsLazyFile, CapabilitySet localFileCapabilities)
{
  return serverSupportsLazyFile && hasAll(localFileCapabilities, kPlatformFileRead | kPlatformFilePromise);
}

} // namespace deskflow::clipboard