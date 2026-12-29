/*
 * Deskflow-Pro
 */

#include "deskflow/mesh/input/MeshInputOwnership.h"
#include "platform/MSWindowsHookRelayPack.h"

#include <QtTest/QtTest>

class MeshInputOwnershipTests : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void mesh_primaryInjected_updatesOnly();
  void mesh_remoteInjected_reclaims();
  void mesh_remotePhysical_forwards();
  void mesh_primaryPhysical_localBorder();
  void legacy_nonMesh_reclaimPhysicalWhenOnRemote();
  void legacy_nonMesh_forwardWhenInjectedOnRemote();
  void reclaimInjected_whenMesh();
  void reclaimInjected_injectedIgnoredWhenNotMesh();
  void reclaimPhysical_legacyAfterGrace();
  void reclaimPhysical_suppressedDuringGrace();
  void relayKey_matchesPointerGate();
  void relay_fourMeshStates();
  void relay_nonMesh_alwaysTrue();
  void winRelayPack_negativeY_and_wheel();
  void winRelayPack_relayExecutionBit();
};

void MeshInputOwnershipTests::mesh_primaryInjected_updatesOnly()
{
  using namespace deskflow::mesh::input;
  QCOMPARE(primaryMotionAction(true, true, false), PrimaryMotionAction::UpdateInjectedPositionOnly);
}

void MeshInputOwnershipTests::mesh_remoteInjected_reclaims()
{
  using namespace deskflow::mesh::input;
  QCOMPARE(primaryMotionAction(true, false, false), PrimaryMotionAction::ReclaimPrimaryFromInjected);
}

void MeshInputOwnershipTests::mesh_remotePhysical_forwards()
{
  using namespace deskflow::mesh::input;
  QCOMPARE(primaryMotionAction(true, false, true), PrimaryMotionAction::ForwardToRemote);
}

void MeshInputOwnershipTests::mesh_primaryPhysical_localBorder()
{
  using namespace deskflow::mesh::input;
  QCOMPARE(primaryMotionAction(true, true, true), PrimaryMotionAction::LocalBorderSwitch);
}

void MeshInputOwnershipTests::legacy_nonMesh_reclaimPhysicalWhenOnRemote()
{
  using namespace deskflow::mesh::input;
  QCOMPARE(primaryMotionAction(false, false, true), PrimaryMotionAction::ReclaimPrimaryFromPhysical);
}

void MeshInputOwnershipTests::legacy_nonMesh_forwardWhenInjectedOnRemote()
{
  using namespace deskflow::mesh::input;
  QCOMPARE(primaryMotionAction(false, false, false), PrimaryMotionAction::ForwardToRemote);
}

void MeshInputOwnershipTests::reclaimInjected_whenMesh()
{
  using namespace deskflow::mesh::input;
  QVERIFY(shouldReclaimPrimaryFromMeshPointer(true, false, 1, 0, false, 0, 600, 12));
  QVERIFY(!shouldReclaimPrimaryFromMeshPointer(true, true, 20, 0, false, 0, 600, 12));
}

void MeshInputOwnershipTests::reclaimInjected_injectedIgnoredWhenNotMesh()
{
  using namespace deskflow::mesh::input;
  QVERIFY(!shouldReclaimPrimaryFromMeshPointer(false, false, 5, 5, false, 0, 600, 12));
}

void MeshInputOwnershipTests::reclaimPhysical_legacyAfterGrace()
{
  using namespace deskflow::mesh::input;
  QVERIFY(shouldReclaimPrimaryFromMeshPointer(false, true, 0, 0, true, 1000, 600, 12));
  QVERIFY(shouldReclaimPrimaryFromMeshPointer(false, true, 20, 0, false, 1000, 600, 12));
}

void MeshInputOwnershipTests::reclaimPhysical_suppressedDuringGrace()
{
  using namespace deskflow::mesh::input;
  QVERIFY(!shouldReclaimPrimaryFromMeshPointer(false, true, 20, 0, false, 100, 600, 12));
}

void MeshInputOwnershipTests::relayKey_matchesPointerGate()
{
  using namespace deskflow::mesh::input;
  QCOMPARE(shouldRelayKeyToActive(true, true, false), shouldRelayMouseButtonToActive(true, true, false));
  QVERIFY(!shouldRelayKeyToActive(true, false, false));
}

void MeshInputOwnershipTests::relay_fourMeshStates()
{
  using namespace deskflow::mesh::input;
  QVERIFY(!shouldRelayMouseButtonToActive(true, true, false));
  QVERIFY(!shouldRelayMouseButtonToActive(true, false, false));
  QVERIFY(shouldRelayMouseButtonToActive(true, false, true));
  QVERIFY(shouldRelayMouseButtonToActive(true, true, true));
}

void MeshInputOwnershipTests::relay_nonMesh_alwaysTrue()
{
  using namespace deskflow::mesh::input;
  QVERIFY(shouldRelayMouseButtonToActive(false, true, false));
  QVERIFY(shouldRelayMouseButtonToActive(false, false, true));
}

static void assertRoundTrip(const int32_t payload, const bool injected, const bool relayExecution)
{
  using namespace deskflow::win_hook_relay;
  bool outInjected = false;
  bool outRelay = false;
  int32_t outPayload = 0;
  const auto packed = packInt32LParamRelay(payload, injected, relayExecution);
  unpackInt32LParamRelay(packed, outPayload, outInjected, outRelay);
  QCOMPARE(outPayload, payload);
  QCOMPARE(outInjected, injected);
  QCOMPARE(outRelay, relayExecution);
}

void MeshInputOwnershipTests::winRelayPack_negativeY_and_wheel()
{
  assertRoundTrip(-100, false, false);
  assertRoundTrip(-100, true, true);
  assertRoundTrip(-120, false, false);
  assertRoundTrip(-120, true, false);
  assertRoundTrip(0, true, true);
  assertRoundTrip(48000, false, false);
}

void MeshInputOwnershipTests::winRelayPack_relayExecutionBit()
{
  using namespace deskflow::win_hook_relay;
  bool injected = false;
  bool relay = false;
  int32_t payload = 0;
  unpackInt32LParamRelay(packInt32LParamRelay(42, true, true), payload, injected, relay);
  QCOMPARE(payload, 42);
  QCOMPARE(injected, true);
  QCOMPARE(relay, true);
}

QTEST_MAIN(MeshInputOwnershipTests)
#include "MeshInputOwnershipTests.moc"