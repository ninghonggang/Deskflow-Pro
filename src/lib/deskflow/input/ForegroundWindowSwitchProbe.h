/*
 * Deskflow-Pro — local foreground window state for switch gating (M3 / D-04)
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

namespace deskflow::input {

struct ForegroundWindowState
{
  bool fullScreen = false;
  bool maximized = false;
};

/** Best-effort probe of the local foreground window (primary machine only). */
void probeLocalForegroundForSwitch(ForegroundWindowState &stateOut);

} // namespace deskflow::input