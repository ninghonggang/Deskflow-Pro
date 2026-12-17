/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/mesh/LocalInputRouter.h"
#include "deskflow/mesh/MeshOrchestrator.h"
#include "deskflow/mesh/StaticNodeRegistry.h"
#include "deskflow/mesh/StarHubStrategy.h"
#include "deskflow/mesh/SymmetricListenAndDialStrategy.h"

#include <QtTest>

using namespace deskflow::mesh;

class MeshOrchestratorTests : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void symmetricTwoNodePlan();
  void starHubClientOnlyDialsHub();
  void inputRouterFollowsScreen();
};

void MeshOrchestratorTests::symmetricTwoNodePlan()
{
  StaticNodeRegistry registry(
      QStringLiteral("NhgMacBook"),
      {MeshPeerEndpoint{QStringLiteral("DESKTOP-WIN"), QStringLiteral("192.168.0.17"), 24800}}
  );
  SymmetricListenAndDialStrategy strategy;
  LocalInputRouter router(QStringLiteral("NhgMacBook"));
  MeshOrchestrator orchestrator(strategy, registry, router);

  const auto plan = orchestrator.runtimePlan();
  QCOMPARE(plan.listenOnDefaultPort, true);
  QCOMPARE(plan.outboundLinks.size(), 1);
  QCOMPARE(plan.outboundLinks.at(0).peer.host, QStringLiteral("192.168.0.17"));
  QCOMPARE(plan.layoutAuthorityScreenName, QStringLiteral("DESKTOP-WIN"));
}

void MeshOrchestratorTests::starHubClientOnlyDialsHub()
{
  StaticNodeRegistry registry(
      QStringLiteral("DESKTOP-WIN"),
      {MeshPeerEndpoint{QStringLiteral("NhgMacBook"), QStringLiteral("192.168.0.1"), 24800}}
  );
  StarHubStrategy strategy(QStringLiteral("NhgMacBook"));
  LocalInputRouter router(QStringLiteral("DESKTOP-WIN"));
  MeshOrchestrator orchestrator(strategy, registry, router);

  const auto plan = orchestrator.runtimePlan();
  QCOMPARE(plan.listenOnDefaultPort, false);
  QCOMPARE(plan.outboundLinks.size(), 1);
  QCOMPARE(plan.outboundLinks.at(0).peer.screenName, QStringLiteral("NhgMacBook"));
}

void MeshOrchestratorTests::inputRouterFollowsScreen()
{
  LocalInputRouter router(QStringLiteral("A"));
  QCOMPARE(router.activePrimaryScreen(), QStringLiteral("A"));
  router.onActiveScreenChanged(QStringLiteral("B"));
  QCOMPARE(router.activePrimaryScreen(), QStringLiteral("B"));
}

QTEST_MAIN(MeshOrchestratorTests)
#include "MeshOrchestratorTests.moc"