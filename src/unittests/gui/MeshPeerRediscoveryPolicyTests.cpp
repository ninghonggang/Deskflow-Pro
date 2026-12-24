/*
 * Deskflow-Pro — ROAM-2 policy unit tests
 */

#include "gui/usecases/MeshPeerRediscoveryPolicy.h"

#include <QtTest/QtTest>

using namespace deskflow::gui::usecases;

class MeshPeerRediscoveryPolicyTests : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void deferDialWhenTcpDown()
  {
    QVERIFY(!shouldLaunchOutboundToPeer(false));
    QVERIFY(shouldLaunchOutboundToPeer(true));
  }

  void broadcastBeforeHints()
  {
    QVERIFY(preferBroadcastBeforeDirectedHints());
  }
};

QTEST_MAIN(MeshPeerRediscoveryPolicyTests)
#include "MeshPeerRediscoveryPolicyTests.moc"