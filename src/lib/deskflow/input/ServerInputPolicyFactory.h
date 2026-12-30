/*
 * Deskflow-Pro — build input ownership + switch policy at server bootstrap (MB-I1/I2)
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/input/InputOwnershipService.h"
#include "deskflow/input/ServerBootstrapOptions.h"
#include "deskflow/input/SwitchPolicy.h"

namespace deskflow::input {

[[nodiscard]] InputOwnershipService makeInputOwnershipService(const ServerBootstrapOptions &bootstrap);
[[nodiscard]] SwitchPolicy makeDefaultSwitchPolicy();

} // namespace deskflow::input