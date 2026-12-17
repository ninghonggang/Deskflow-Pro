/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/mesh/MeshConnectionStrategyRegistry.h"

#include "common/Settings.h"
#include "deskflow/mesh/StarHubStrategy.h"
#include "deskflow/mesh/SymmetricListenAndDialStrategy.h"

namespace deskflow::mesh {

namespace {

class RegistryStarHubStrategy final : public IMeshConnectionStrategy
{
public:
  [[nodiscard]] QString strategyId() const override
  {
    return QStringLiteral("star-hub");
  }

  [[nodiscard]] MeshRuntimePlan buildPlan(const INodeRegistry &registry) const override
  {
    QString hub = registry.localScreenName();
    for (const auto &peer : registry.groupPeers()) {
      if (!peer.screenName.isEmpty() &&
          QString::compare(peer.screenName, hub, Qt::CaseInsensitive) < 0) {
        hub = peer.screenName;
      }
    }
    if (hub.isEmpty() && !registry.groupPeers().isEmpty()) {
      hub = registry.groupPeers().first().screenName;
    }
    return StarHubStrategy(hub).buildPlan(registry);
  }
};

SymmetricListenAndDialStrategy kSymmetricStrategy;
RegistryStarHubStrategy kStarHubStrategy;

} // namespace

MeshConnectionStrategyRegistry &MeshConnectionStrategyRegistry::instance()
{
  static MeshConnectionStrategyRegistry registry;
  return registry;
}

void ensureMeshConnectionStrategiesRegistered()
{
  MeshConnectionStrategyRegistry::instance().ensureBuiltinStrategiesRegistered();
}

void registerSymmetricListenAndDialStrategy()
{
  MeshConnectionStrategyRegistry::instance().registerStrategy(&kSymmetricStrategy);
}

void registerStarHubMeshStrategy()
{
  MeshConnectionStrategyRegistry::instance().registerStrategy(&kStarHubStrategy);
}

void MeshConnectionStrategyRegistry::ensureBuiltinStrategiesRegistered() const
{
  if (m_builtinsRegistered) {
    return;
  }
  m_builtinsRegistered = true;
  registerSymmetricListenAndDialStrategy();
  registerStarHubMeshStrategy();
}

void MeshConnectionStrategyRegistry::registerStrategy(IMeshConnectionStrategy *strategy)
{
  if (!strategy) {
    return;
  }
  for (const auto *existing : m_strategies) {
    if (existing && existing->strategyId() == strategy->strategyId()) {
      return;
    }
  }
  m_strategies.push_back(strategy);
}

void MeshConnectionStrategyRegistry::setPreferredStrategyId(const QString &id)
{
  m_preferredId = id;
}

IMeshConnectionStrategy *MeshConnectionStrategyRegistry::activeStrategy() const
{
  ensureBuiltinStrategiesRegistered();

  const auto stored = Settings::value(Settings::Pairing::MeshConnectionStrategyId).toString();
  QString want = stored;
  if (want.isEmpty()) {
    const auto meshOn = Settings::value(Settings::Pairing::SymmetricMeshEnabled);
    const bool symmetric =
        !meshOn.isValid() || meshOn.toBool();
    want = symmetric ? QStringLiteral("symmetric-listen-dial") : QStringLiteral("star-hub");
  }

  for (auto *strategy : m_strategies) {
    if (strategy && strategy->strategyId() == want) {
      return strategy;
    }
  }
  for (auto *strategy : m_strategies) {
    if (strategy && strategy->strategyId() == m_preferredId) {
      return strategy;
    }
  }
  return m_strategies.empty() ? nullptr : m_strategies.front();
}

} // namespace deskflow::mesh