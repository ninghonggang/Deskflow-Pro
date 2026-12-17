/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/mesh/MeshTypes.h"

#include <QString>
#include <QVector>

namespace deskflow::mesh {

class INodeRegistry
{
public:
  virtual ~INodeRegistry() = default;

  [[nodiscard]] virtual QString localScreenName() const = 0;
  [[nodiscard]] virtual QVector<MeshPeerEndpoint> groupPeers() const = 0;
};

} // namespace deskflow::mesh