/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/clipboard/ClipboardOrchestrator.h"

#include "base/Log.h"
#include "deskflow/clipboard/TransferPolicy.h"

namespace deskflow::clipboard {

ClipboardOrchestrator::ClipboardOrchestrator(CapabilityRegistry &registry, IClipboardHost &host)
    : m_registry(registry),
      m_host(host),
      m_transfer(host)
{
}

void ClipboardOrchestrator::registerPeerCapabilities(const std::string &peerName, bool legacyFileClipboardSupported)
{
  m_registry.setPeerCapabilities(
      peerName, TransferPolicy::peerCapsFromLegacyFileClipboardSupported(legacyFileClipboardSupported)
  );
}

void ClipboardOrchestrator::unregisterPeer(const std::string &peerName)
{
  m_registry.removePeer(peerName);
}

bool ClipboardOrchestrator::peerSupportsLazyFile(const std::string &peerName) const
{
  return TransferPolicy::peerSupportsLazyFileProtocol(m_registry, peerName);
}

bool ClipboardOrchestrator::peerSupportsLazyFile(bool legacyFileClipboardSupported, const std::string &peerName) const
{
  if (!legacyFileClipboardSupported) {
    return false;
  }
  return peerSupportsLazyFile(peerName);
}

void ClipboardOrchestrator::syncLazyFileClipboard(const std::vector<std::string> &secondaryPeerNames)
{
  const auto decision = TransferPolicy::decide(m_registry, secondaryPeerNames, true);
  const bool lazy = decision.lazyFile;
  if (lazy != m_lazyFileClipboardEffective) {
    LOG_DEBUG("file clip: lazy file clipboard %s on the primary", lazy ? "enabled" : "disabled");
    m_lazyFileClipboardEffective = lazy;
  }
}

} // namespace deskflow::clipboard