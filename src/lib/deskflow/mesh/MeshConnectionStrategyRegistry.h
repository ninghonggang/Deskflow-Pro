/*
 * Deskflow-Pro — static plugin registry for mesh connection strategies
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/mesh/IMeshConnectionStrategy.h"

#include <QString>
#include <vector>

namespace deskflow::mesh {

class MeshConnectionStrategyRegistry
{
public:
  static MeshConnectionStrategyRegistry &instance();

  void ensureBuiltinStrategiesRegistered() const;
  void registerStrategy(IMeshConnectionStrategy *strategy);
  [[nodiscard]] IMeshConnectionStrategy *resolveStrategy(const QString &strategyId) const;
  void setPreferredStrategyId(const QString &id);

private:
  MeshConnectionStrategyRegistry() = default;

  mutable bool m_builtinsRegistered{false};
  std::vector<IMeshConnectionStrategy *> m_strategies;
  QString m_preferredId = QStringLiteral("symmetric-listen-dial");
};

void ensureMeshConnectionStrategiesRegistered();

void registerSymmetricListenAndDialStrategy();
void registerStarHubMeshStrategy();

} // namespace deskflow::mesh