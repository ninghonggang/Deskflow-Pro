/*
 * Deskflow-Pro
 */

#include "deskflow/mesh/MeshLayoutSyncPolicy.h"

#include <QtTest/QtTest>

using namespace deskflow::mesh;

class MeshLayoutSyncPolicyTests : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void manualBeatsDefault()
  {
    ScreenLayout manual;
    manual.editSource = LayoutEditSource::Manual;
    manual.modifiedAtUtcMs = 100;
    manual.revision = 1;

    ScreenLayout def;
    def.editSource = LayoutEditSource::Default;
    def.modifiedAtUtcMs = 999;
    def.revision = 99;

    QCOMPARE(decideLayoutSync(std::optional{manual}, def), LayoutSyncDecision::KeepLocal);
    QCOMPARE(decideLayoutSync(std::optional{def}, manual), LayoutSyncDecision::AcceptIncoming);
  }

  void newerManualWins()
  {
    ScreenLayout older;
    older.editSource = LayoutEditSource::Manual;
    older.modifiedAtUtcMs = 100;
    older.revision = 5;

    ScreenLayout newer;
    newer.editSource = LayoutEditSource::Manual;
    newer.modifiedAtUtcMs = 200;
    newer.revision = 3;

    QCOMPARE(decideLayoutSync(std::optional{older}, newer), LayoutSyncDecision::AcceptIncoming);
    QCOMPARE(decideLayoutSync(std::optional{newer}, older), LayoutSyncDecision::KeepLocal);
  }
};

QTEST_MAIN(MeshLayoutSyncPolicyTests)
#include "MeshLayoutSyncPolicyTests.moc"