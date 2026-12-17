/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/mesh/input/SwitchCondition.h"

namespace deskflow::mesh::input {

class SwitchConditionRegistry
{
public:
  SwitchConditionRegistry();

  [[nodiscard]] bool preventsSwitch(const SwitchEvaluationContext &ctx) const;

private:
  CornerSwitchCondition m_corner;
  LockToComputerSwitchCondition m_lockToComputer;
};

} // namespace deskflow::mesh::input