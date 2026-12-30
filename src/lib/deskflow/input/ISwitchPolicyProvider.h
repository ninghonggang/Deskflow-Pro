/*
 * Deskflow-Pro — injectable switch policy (MB-I2)
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/input/SwitchPolicy.h"

namespace deskflow::input {

class ISwitchPolicyProvider
{
public:
  virtual ~ISwitchPolicyProvider() = default;
  [[nodiscard]] virtual SwitchPolicy createSwitchPolicy() const = 0;
};

class DefaultSwitchPolicyProvider final : public ISwitchPolicyProvider
{
public:
  [[nodiscard]] SwitchPolicy createSwitchPolicy() const override;
};

[[nodiscard]] const ISwitchPolicyProvider &defaultSwitchPolicyProvider();

} // namespace deskflow::input