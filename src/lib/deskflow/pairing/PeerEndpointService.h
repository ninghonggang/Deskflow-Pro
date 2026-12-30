/*
 * Deskflow-Pro — apply ROAM / discovery peer endpoint rules (pairing domain)
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/mesh/ILocalAddressProbe.h"
#include "deskflow/pairing/IPeerEndpointStore.h"

#include <functional>

namespace deskflow::pairing {

class PeerEndpointService
{
public:
  PeerEndpointService(IPeerEndpointStore &store, const deskflow::mesh::ILocalAddressProbe &localProbe);

  /**
   * Persist inbound TLS peer screen when mesh group is configured (server has connected).
   * @return true if settings were saved.
   */
  [[nodiscard]] bool recordInboundPeerScreen(const QString &peerScreenName);

  /** @return true if host and/or screen changed and settings were saved (triggers outbound dial). */
  [[nodiscard]] bool applyPeerEndpoint(
      const QString &screenName, const QString &host, quint16 port,
      const std::function<bool(const QString &)> &isExpectedPeerScreen
  );

  void setLastPeerStableId(const QString &stableId);

  /** Outbound client log: discovered server IP (no screen rename). */
  void recordOutboundDiscoveredHost(const QString &host);

private:
  [[nodiscard]] bool isLocalPeerHost(const QString &host) const;

  IPeerEndpointStore &m_store;
  const deskflow::mesh::ILocalAddressProbe &m_localProbe;
};

} // namespace deskflow::pairing