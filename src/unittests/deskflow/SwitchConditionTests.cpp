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
  void maximizedAllowedUnlessConfigured();
};

void SwitchConditionTests::fullScreenPreventsUnlessExplicit()
{
  deskflow::mesh::input::SwitchEvaluationContext ctx;
  ctx.activeAppFullScreen = true;
  ctx.preventSwitchWhenFullScreen = true;
  deskflow::mesh::input::SwitchConditionRegistry registry;
  QVERIFY(registry.preventsSwitch(ctx));
  ctx.explicitSwitch = true;
  QVERIFY(!registry.preventsSwitch(ctx));
  ctx.explicitSwitch = false;
  ctx.preventSwitchWhenFullScreen = false;
  QVERIFY(!registry.preventsSwitch(ctx));
}

void SwitchConditionTests::maximizedAllowedUnlessConfigured()
{
  deskflow::mesh::input::SwitchEvaluationContext ctx;
  ctx.activeAppMaximized = true;
  ctx.preventSwitchWhenMaximized = false;
  deskflow::mesh::input::SwitchConditionRegistry registry;
  QVERIFY(!registry.preventsSwitch(ctx));
  ctx.preventSwitchWhenMaximized = true;
  QVERIFY(registry.preventsSwitch(ctx));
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