/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/clipboard/CapabilityRegistry.h"

namespace deskflow::clipboard {

void CapabilityRegistry::setLocalPrimaryCapabilities(CapabilitySet caps)
{
  m_localPrimary = caps;
}

CapabilitySet CapabilityRegistry::localPrimaryCapabilities() const
{
  return m_localPrimary;
}

void CapabilityRegistry::setPeerCapabilities(const std::string &peerName, CapabilitySet caps)
{
  m_peers[peerName] = caps;
}

void CapabilityRegistry::removePeer(const std::string &peerName)
{
  m_peers.erase(peerName);
}

CapabilitySet CapabilityRegistry::peerCapabilities(const std::string &peerName) const
{
  const auto i = m_peers.find(peerName);
  if (i == m_peers.end()) {
    return 0;
  }
  return i->second;
}

bool CapabilityRegistry::peerSupports(const std::string &peerName, CapabilitySet required) const
{
  return hasAll(peerCapabilities(peerName), required);
}

} // namespace deskflow::clipboard