/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/mesh/MeshConnectionStrategyRegistry.h"
#include "deskflow/mesh/StaticNodeRegistry.h"
#include "deskflow/mesh/SymmetricListenAndDialStrategy.h"

#include <QTest>

class MeshConnectionStrategyRegistryTests : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void registersBuiltinStrategies();
  void symmetricPlanListenAndOutbound();
};

void MeshConnectionStrategyRegistryTests::registersBuiltinStrategies()
{
  deskflow::mesh::ensureMeshConnectionStrategiesRegistered();
  auto *symmetric =
      deskflow::mesh::MeshConnectionStrategyRegistry::instance().resolveStrategy(QStringLiteral("symmetric-listen-dial"));
  QVERIFY(symmetric);
  QCOMPARE(symmetric->strategyId(), QStringLiteral("symmetric-listen-dial"));
  QVERIFY(deskflow::mesh::MeshConnectionStrategyRegistry::instance().resolveStrategy(QStringLiteral("missing")) ==
          nullptr);
}

void MeshConnectionStrategyRegistryTests::symmetricPlanListenAndOutbound()
{
  deskflow::mesh::SymmetricListenAndDialStrategy strategy;
  deskflow::mesh::StaticNodeRegistry registry(
      QStringLiteral("NhgMacBook"),
      {deskflow::mesh::MeshPeerEndpoint{QStringLiteral("DESKTOP-WIN"), QStringLiteral("192.168.0.17"), 24800}}
  );
  const auto plan = strategy.buildPlan(registry);
  QVERIFY(plan.listenOnDefaultPort);
  QCOMPARE(plan.outboundLinks.size(), 1);
  QCOMPARE(plan.outboundLinks.first().peer.host, QStringLiteral("192.168.0.17"));
}

QTEST_MAIN(MeshConnectionStrategyRegistryTests)
#include "MeshConnectionStrategyRegistryTests.moc"