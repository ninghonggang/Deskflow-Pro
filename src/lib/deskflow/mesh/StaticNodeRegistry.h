/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/mesh/INodeRegistry.h"

namespace deskflow::mesh {

class StaticNodeRegistry final : public INodeRegistry
{
public:
  StaticNodeRegistry(QString localScreen, QVector<MeshPeerEndpoint> peers);

  [[nodiscard]] QString localScreenName() const override;
  [[nodiscard]] QVector<MeshPeerEndpoint> groupPeers() const override;

private:
  QString m_localScreen;
  QVector<MeshPeerEndpoint> m_peers;
};

} // namespace deskflow::mesh