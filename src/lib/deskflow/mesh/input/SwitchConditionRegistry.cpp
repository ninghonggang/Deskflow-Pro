/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/mesh/input/SwitchConditionRegistry.h"

namespace deskflow::mesh::input {

SwitchConditionRegistry::SwitchConditionRegistry()
{
  registerCondition(std::make_unique<CornerSwitchCondition>());
  registerCondition(std::make_unique<FullScreenSwitchCondition>());
  registerCondition(std::make_unique<MaximizedSwitchCondition>());
  registerCondition(std::make_unique<LockToComputerSwitchCondition>());
}

void SwitchConditionRegistry::registerCondition(std::unique_ptr<SwitchCondition> condition)
{
  if (condition != nullptr) {
    m_conditions.push_back(std::move(condition));
  }
}

bool SwitchConditionRegistry::preventsSwitch(const SwitchEvaluationContext &ctx) const
{
  if (ctx.explicitSwitch) {
    return false;
  }
  for (const auto &condition : m_conditions) {
    if (condition != nullptr && condition->preventsSwitch(ctx)) {
      return true;
    }
  }
  return false;
}

} // namespace deskflow::mesh::input