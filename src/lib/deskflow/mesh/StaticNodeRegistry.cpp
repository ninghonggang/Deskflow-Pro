/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/mesh/StaticNodeRegistry.h"

namespace deskflow::mesh {

StaticNodeRegistry::StaticNodeRegistry(QString localScreen, QVector<MeshPeerEndpoint> peers)
    : m_localScreen(std::move(localScreen)),
      m_peers(std::move(peers))
{
}

QString StaticNodeRegistry::localScreenName() const
{
  return m_localScreen;
}

QVector<MeshPeerEndpoint> StaticNodeRegistry::groupPeers() const
{
  return m_peers;
}

} // namespace deskflow::mesh