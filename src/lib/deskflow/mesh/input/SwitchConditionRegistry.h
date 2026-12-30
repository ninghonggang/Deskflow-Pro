/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/mesh/input/SwitchCondition.h"

#include <memory>
#include <vector>

namespace deskflow::mesh::input {

class SwitchConditionRegistry
{
public:
  SwitchConditionRegistry();
  SwitchConditionRegistry(SwitchConditionRegistry &&) noexcept = default;
  SwitchConditionRegistry &operator=(SwitchConditionRegistry &&) noexcept = default;
  SwitchConditionRegistry(const SwitchConditionRegistry &) = delete;
  SwitchConditionRegistry &operator=(const SwitchConditionRegistry &) = delete;

  void registerCondition(std::unique_ptr<SwitchCondition> condition);

  [[nodiscard]] bool preventsSwitch(const SwitchEvaluationContext &ctx) const;

private:
  std::vector<std::unique_ptr<SwitchCondition>> m_conditions;
};

} // namespace deskflow::mesh::input