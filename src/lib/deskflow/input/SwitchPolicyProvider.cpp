/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/input/ISwitchPolicyProvider.h"

#include "deskflow/input/ServerInputPolicyFactory.h"

namespace deskflow::input {

SwitchPolicy DefaultSwitchPolicyProvider::createSwitchPolicy() const
{
  return makeDefaultSwitchPolicy();
}

const ISwitchPolicyProvider &defaultSwitchPolicyProvider()
{
  static DefaultSwitchPolicyProvider kProvider;
  return kProvider;
}

} // namespace deskflow::input