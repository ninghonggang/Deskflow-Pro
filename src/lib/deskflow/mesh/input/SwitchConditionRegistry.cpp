/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/mesh/input/SwitchConditionRegistry.h"

namespace deskflow::mesh::input {

SwitchConditionRegistry::SwitchConditionRegistry() = default;

bool SwitchConditionRegistry::preventsSwitch(const SwitchEvaluationContext &ctx) const
{
  if (m_corner.preventsSwitch(ctx)) {
    return true;
  }
  return m_lockToComputer.preventsSwitch(ctx);
}

} // namespace deskflow::mesh::input