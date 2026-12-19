/*
 * Deskflow-Pro
 */

#include "deskflow/mesh/input/SwitchConditionRegistry.h"

#include <QtTest/QtTest>

class SwitchConditionTests : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void cornerPreventsSwitch();
  void lockToComputerPreventsSwitch();
  void fullScreenPreventsUnlessExplicit();
};

void SwitchConditionTests::fullScreenPreventsUnlessExplicit()
{
  deskflow::mesh::input::SwitchEvaluationContext ctx;
  ctx.activeAppFullScreen = true;
  deskflow::mesh::input::SwitchConditionRegistry registry;
  QVERIFY(registry.preventsSwitch(ctx));
  ctx.explicitSwitch = true;
  QVERIFY(!registry.preventsSwitch(ctx));
}

void SwitchConditionTests::cornerPreventsSwitch()
{
  deskflow::mesh::input::SwitchEvaluationContext ctx;
  ctx.cornerMask = 0x1;
  ctx.cornerSize = 5;
  ctx.activeCornerBits = 0x1;
  deskflow::mesh::input::SwitchConditionRegistry registry;
  QVERIFY(registry.preventsSwitch(ctx));
}

void SwitchConditionTests::lockToComputerPreventsSwitch()
{
  deskflow::mesh::input::SwitchEvaluationContext ctx;
  ctx.lockedToComputer = true;
  deskflow::mesh::input::SwitchConditionRegistry registry;
  QVERIFY(registry.preventsSwitch(ctx));
}

QTEST_MAIN(SwitchConditionTests)
#include "SwitchConditionTests.moc"