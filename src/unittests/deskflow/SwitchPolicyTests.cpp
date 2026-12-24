/*
 * Deskflow-Pro
 */

#include "deskflow/input/SwitchPolicy.h"

#include "deskflow/mesh/input/SwitchCondition.h"

#include <QtTest/QtTest>

class SwitchPolicyTests : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void lockedComputerBlocks();
  void defaultAllows();
};

void SwitchPolicyTests::lockedComputerBlocks()
{
  deskflow::input::SwitchPolicy policy;
  deskflow::mesh::input::SwitchEvaluationContext ctx;
  ctx.lockedToComputer = true;
  const auto decision = policy.evaluate(ctx);
  QVERIFY(!decision.allowed);
  QVERIFY(decision.blockReason != nullptr);
}

void SwitchPolicyTests::defaultAllows()
{
  deskflow::input::SwitchPolicy policy;
  deskflow::mesh::input::SwitchEvaluationContext ctx;
  const auto decision = policy.evaluate(ctx);
  QVERIFY(decision.allowed);
}

QTEST_MAIN(SwitchPolicyTests)
#include "SwitchPolicyTests.moc"