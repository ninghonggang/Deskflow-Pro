/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/clipboard/ClipboardOrchestrator.h"

#include "base/Log.h"
#include "deskflow/clipboard/TransferPolicy.h"

#include <atomic>

namespace deskflow::clipboard {

namespace {

std::atomic<bool> s_lazyFileClipboardEnabled{false};

void setLazyFileClipboardEnabled(bool enabled)
{
  s_lazyFileClipboardEnabled.store(enabled, std::memory_order_relaxed);
}

} // namespace

ClipboardOrchestrator::ClipboardOrchestrator(CapabilityRegistry &registry, IClipboardHost &host)
    : m_registry(registry),
      m_host(host),
      m_transfer(host)
{
}

bool ClipboardOrchestrator::lazyFileClipboardEnabled()
{
  return s_lazyFileClipboardEnabled.load(std::memory_order_relaxed);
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
  const bool lazy = TransferPolicy::effectiveLazyFileClipboard(m_registry, secondaryPeerNames);
  if (lazy != lazyFileClipboardEnabled()) {
    LOG_DEBUG("file clip: lazy file clipboard %s on the primary", lazy ? "enabled" : "disabled");
    setLazyFileClipboardEnabled(lazy);
  }
}

void ClipboardOrchestrator::syncClientLazyFileClipboard(bool serverSupportsLazyFile, CapabilitySet localFileCapabilities)
{
  const bool lazy =
      serverSupportsLazyFile &&
      hasAll(localFileCapabilities, kPlatformFileRead | kPlatformFilePromise);
  if (lazy != lazyFileClipboardEnabled()) {
    LOG_DEBUG("file clip: lazy file clipboard %s on the client", lazy ? "enabled" : "disabled");
    setLazyFileClipboardEnabled(lazy);
  }
}

} // namespace deskflow::clipboard