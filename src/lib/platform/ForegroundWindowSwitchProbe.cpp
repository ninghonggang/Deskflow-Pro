/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/input/ForegroundWindowSwitchProbe.h"

namespace deskflow::input {

void probeLocalForegroundForSwitch(ForegroundWindowState &stateOut)
{
  stateOut = ForegroundWindowState{};
}

} // namespace deskflow::input