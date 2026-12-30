/*
 * Deskflow-Pro — inbound mesh peer pairing + ROAM side effects (mesh domain)
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include <QString>

#include <optional>
#include <string>

namespace deskflow::pairing {
class PeerEndpointService;
}

namespace deskflow::mesh {

struct MeshPeerEndpointIpcPayload
{
  QString peerScreen;
  QString inboundHost;
  quint16 servicePort = 0;
};

/**
 * Persist pairing hints and build GUI ROAM IPC payload when inbound TLS peer connects.
 * @return payload for @c meshPeerEndpoint IPC when inbound IPv4 is known.
 */
[[nodiscard]] std::optional<MeshPeerEndpointIpcPayload> applyInboundMeshPeerConnect(
    deskflow::pairing::PeerEndpointService &pairingEndpoints, const QString &peerScreenName,
    const std::string &meshStableId, const std::string &inboundPeerHostIpv4, quint16 coreServicePort
);

} // namespace deskflow::mesh