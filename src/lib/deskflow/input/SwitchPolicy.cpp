/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/input/SwitchPolicy.h"

#include "deskflow/mesh/input/SwitchCondition.h"

namespace deskflow::input {

SwitchPolicy::SwitchPolicy() = default;

SwitchDecision SwitchPolicy::evaluate(const deskflow::mesh::input::SwitchEvaluationContext &ctx) const
{
  if (m_registry.preventsSwitch(ctx)) {
    if (ctx.lockedToComputer) {
      return {false, "locked-to-computer"};
    }
    return {false, "corner-or-foreground-block"};
  }
  return {true, nullptr};
}

} // namespace deskflow::input