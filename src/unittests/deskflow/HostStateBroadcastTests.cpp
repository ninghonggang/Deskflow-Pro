/*
 * Deskflow-Pro
 */

#include "deskflow/mesh/HostStateBroadcast.h"
#include "deskflow/mesh/MeshHostStateRegistry.h"
#include "deskflow/ProtocolTypes.h"

#include <QtTest/QtTest>

class HostStateBroadcastTests : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void acceptsRemoteInputBlockedWhenScreensaver();
};

void HostStateBroadcastTests::acceptsRemoteInputBlockedWhenScreensaver()
{
  deskflow::mesh::MeshHostStateRegistry::setScreensaverActive(true);
  const auto flags = deskflow::mesh::HostStateBroadcast::currentLocalFlags();
  QVERIFY(flags.screensaver);
  QVERIFY(!flags.acceptsRemoteInput);
  deskflow::mesh::MeshHostStateRegistry::setScreensaverActive(false);
}

QTEST_MAIN(HostStateBroadcastTests)
#include "HostStateBroadcastTests.moc"