/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/mesh/MeshGroupRegistryBuilder.h"

#include "deskflow/mesh/MeshTypes.h"

namespace deskflow::mesh {

bool MeshGroupRegistryBuilder::isLocalPeerHost(const QString &host, const ILocalAddressProbe &probe)
{
  return probe.isLocalHost(host);
}

StaticNodeRegistry MeshGroupRegistryBuilder::buildFromSnapshot(const MeshGroupSnapshot &snapshot,
                                                               const ILocalAddressProbe &probe)
{
  const auto local = snapshot.localScreenName;
  const auto host = snapshot.peerHost;
  const auto screen = snapshot.peerScreenName;

  QVector<MeshPeerEndpoint> peers;
  if (!host.isEmpty() && !probe.isLocalHost(host)) {
    MeshPeerEndpoint endpoint;
    endpoint.screenName = screen.isEmpty() ? host : screen;
    endpoint.host = host;
    endpoint.port = kDefaultDeskflowPort;
    peers.append(endpoint);
  }

  return StaticNodeRegistry(local, peers);
}

} // namespace deskflow::mesh