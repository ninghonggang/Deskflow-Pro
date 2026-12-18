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

  void revisionTieBreakerWhenManualAndTimeEqual()
  {
    ScreenLayout lowRev;
    lowRev.editSource = LayoutEditSource::Manual;
    lowRev.modifiedAtUtcMs = 100;
    lowRev.revision = 1;

    ScreenLayout highRev;
    highRev.editSource = LayoutEditSource::Manual;
    highRev.modifiedAtUtcMs = 100;
    highRev.revision = 2;

    QCOMPARE(compareLayoutPrecedence(lowRev, highRev), 1);
    QCOMPARE(compareLayoutPrecedence(highRev, lowRev), -1);
    QCOMPARE(decideLayoutSync(std::optional{lowRev}, highRev), LayoutSyncDecision::AcceptIncoming);
  }

  void defaultVsDefaultUsesModifiedAtThenRevision()
  {
    ScreenLayout older;
    older.editSource = LayoutEditSource::Default;
    older.modifiedAtUtcMs = 10;
    older.revision = 1;

    ScreenLayout newer;
    newer.editSource = LayoutEditSource::Default;
    newer.modifiedAtUtcMs = 20;
    newer.revision = 1;

    QCOMPARE(decideLayoutSync(std::optional{older}, newer), LayoutSyncDecision::AcceptIncoming);

    ScreenLayout sameTimeLowRev = newer;
    sameTimeLowRev.revision = 5;
    ScreenLayout sameTimeHighRev = newer;
    sameTimeHighRev.revision = 8;
    QCOMPARE(decideLayoutSync(std::optional{sameTimeLowRev}, sameTimeHighRev), LayoutSyncDecision::AcceptIncoming);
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