/*
 * Deskflow-Pro
 */

#include "deskflow/mesh/input/MeshInputOwnership.h"

#include <QtTest/QtTest>

class MeshInputOwnershipTests : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void mesh_primaryInjected_updatesOnly();
  void mesh_remoteInjected_reclaims();
  void mesh_remotePhysical_forwards();
  void reclaimInjected_whenMesh();
  void relayKey_matchesPointerGate();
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

void MeshInputOwnershipTests::reclaimInjected_whenMesh()
{
  using namespace deskflow::mesh::input;
  QVERIFY(shouldReclaimPrimaryFromMeshPointer(true, false, 1, 0, false, 0, 600, 12));
  QVERIFY(!shouldReclaimPrimaryFromMeshPointer(true, true, 20, 0, false, 0, 600, 12));
}

void MeshInputOwnershipTests::relayKey_matchesPointerGate()
{
  using namespace deskflow::mesh::input;
  QCOMPARE(
      shouldRelayKeyToActive(true, true, false), shouldRelayMouseButtonToActive(true, true, false)
  );
  QVERIFY(!shouldRelayKeyToActive(true, false, false));
}

QTEST_MAIN(MeshInputOwnershipTests)
#include "MeshInputOwnershipTests.moc"