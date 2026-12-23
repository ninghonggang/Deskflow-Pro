/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/mesh/input/SwitchCondition.h"

namespace deskflow::mesh::input {

bool CornerSwitchCondition::preventsSwitch(const SwitchEvaluationContext &ctx) const
{
  if (ctx.cornerMask == 0 || ctx.cornerSize <= 0) {
    return false;
  }
  return (ctx.activeCornerBits & ctx.cornerMask) != 0;
}

bool LockToComputerSwitchCondition::preventsSwitch(const SwitchEvaluationContext &ctx) const
{
  return ctx.lockedToComputer;
}

bool FullScreenSwitchCondition::preventsSwitch(const SwitchEvaluationContext &ctx) const
{
  if (ctx.explicitSwitch || !ctx.preventSwitchWhenFullScreen) {
    return false;
  }
  return ctx.activeAppFullScreen;
}

bool MaximizedSwitchCondition::preventsSwitch(const SwitchEvaluationContext &ctx) const
{
  if (ctx.explicitSwitch || !ctx.preventSwitchWhenMaximized) {
    return false;
  }
  return ctx.activeAppMaximized;
}

} // namespace deskflow::mesh::input