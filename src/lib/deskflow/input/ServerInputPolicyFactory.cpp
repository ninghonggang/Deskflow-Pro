/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/input/ServerInputPolicyFactory.h"

namespace deskflow::input {

InputOwnershipService makeInputOwnershipService(const ServerBootstrapOptions &)
{
  return InputOwnershipService{InputOwnershipService::defaultReclaimPolicy()};
}

SwitchPolicy makeDefaultSwitchPolicy()
{
  return SwitchPolicy{};
}

} // namespace deskflow::input