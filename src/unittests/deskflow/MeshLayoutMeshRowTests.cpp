/*
 * Deskflow-Pro
 */

#include "deskflow/mesh/MeshLayoutMeshRow.h"

#include <QtTest/QtTest>

using namespace deskflow::mesh;

class MeshLayoutMeshRowTests : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void excludesDisplayTileAndLocalExtended();
  void needsAtLeastTwoMeshComputers();
};

void MeshLayoutMeshRowTests::excludesDisplayTileAndLocalExtended()
{
  ScreenLayout layout;
  ScreenPlacement macA;
  macA.kind = ScreenPlacementKind::MeshComputer;
  macA.screenName = QStringLiteral("MacA");
  macA.virtualRect = QRect(0, 0, 100, 100);
  ScreenPlacement tile;
  tile.kind = ScreenPlacementKind::DisplayTile;
  tile.screenName = QStringLiteral("tile-1");
  tile.virtualRect = QRect(100, 0, 50, 50);
  ScreenPlacement winB;
  winB.kind = ScreenPlacementKind::MeshComputer;
  winB.screenName = QStringLiteral("WinB");
  winB.virtualRect = QRect(200, 0, 100, 100);
  layout.placements = {macA, tile, winB};
  const QStringList localExtended = {QStringLiteral("MacA-Ext")};
  const auto row = meshComputerNamesForRow(layout, localExtended);
  QCOMPARE(row, QStringList({QStringLiteral("MacA"), QStringLiteral("WinB")}));
}

void MeshLayoutMeshRowTests::needsAtLeastTwoMeshComputers()
{
  ScreenLayout layout;
  ScreenPlacement only;
  only.kind = ScreenPlacementKind::MeshComputer;
  only.screenName = QStringLiteral("Only");
  only.virtualRect = QRect(0, 0, 100, 100);
  ScreenPlacement tile;
  tile.kind = ScreenPlacementKind::DisplayTile;
  tile.screenName = QStringLiteral("tile");
  tile.virtualRect = QRect(0, 0, 10, 10);
  layout.placements = {only, tile};
  QVERIFY(meshComputerNamesForRow(layout, {}).isEmpty());
}

QTEST_MAIN(MeshLayoutMeshRowTests)
#include "MeshLayoutMeshRowTests.moc"