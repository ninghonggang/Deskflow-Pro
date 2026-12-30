/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/mesh/input/SwitchConditionRegistry.h"

namespace deskflow::mesh::input {
struct SwitchEvaluationContext;
}

namespace deskflow::input {

struct SwitchDecision {
  bool allowed = true;
  const char *blockReason = nullptr;
};

class SwitchPolicy
{
public:
  SwitchPolicy();
  SwitchPolicy(SwitchPolicy &&) noexcept = default;
  SwitchPolicy &operator=(SwitchPolicy &&) noexcept = default;
  SwitchPolicy(const SwitchPolicy &) = delete;
  SwitchPolicy &operator=(const SwitchPolicy &) = delete;

  [[nodiscard]] SwitchDecision evaluate(const deskflow::mesh::input::SwitchEvaluationContext &ctx) const;

private:
  deskflow::mesh::input::SwitchConditionRegistry m_registry;
};

} // namespace deskflow::input