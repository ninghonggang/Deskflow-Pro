/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/mesh/MeshInboundPeerConnectService.h"

#include "deskflow/pairing/PairingGroupKey.h"
#include "deskflow/pairing/PeerEndpointService.h"

namespace deskflow::mesh {

std::optional<MeshPeerEndpointIpcPayload> applyInboundMeshPeerConnect(
    deskflow::pairing::PeerEndpointService &pairingEndpoints, const QString &peerScreenName,
    const std::string &meshStableId, const std::string &inboundPeerHostIpv4, const quint16 coreServicePort
)
{
  if (deskflow::pairing::hasConfiguredGroupKey()) {
    (void)pairingEndpoints.recordInboundPeerScreen(peerScreenName);
  }
  if (!meshStableId.empty()) {
    pairingEndpoints.setLastPeerStableId(QString::fromStdString(meshStableId));
  }
  if (inboundPeerHostIpv4.empty()) {
    return std::nullopt;
  }
  MeshPeerEndpointIpcPayload out;
  out.peerScreen = peerScreenName;
  out.inboundHost = QString::fromStdString(inboundPeerHostIpv4);
  out.servicePort = coreServicePort;
  return out;
}

} // namespace deskflow::mesh