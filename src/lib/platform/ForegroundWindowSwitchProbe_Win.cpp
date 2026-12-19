/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/input/ForegroundWindowSwitchProbe.h"

#include <windows.h>

namespace deskflow::input {

void probeLocalForegroundForSwitch(ForegroundWindowState &stateOut)
{
  stateOut = ForegroundWindowState{};

  const HWND hwnd = GetForegroundWindow();
  if (hwnd == nullptr || !IsWindow(hwnd)) {
    return;
  }

  WINDOWPLACEMENT placement{};
  placement.length = sizeof(placement);
  if (GetWindowPlacement(hwnd, &placement)) {
    stateOut.maximized = placement.showCmd == SW_SHOWMAXIMIZED;
  }

  RECT windowRect{};
  if (!GetWindowRect(hwnd, &windowRect)) {
    return;
  }

  const HMONITOR monitor = MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST);
  MONITORINFO monitorInfo{};
  monitorInfo.cbSize = sizeof(monitorInfo);
  if (monitor != nullptr && GetMonitorInfo(monitor, &monitorInfo)) {
    const RECT &monitorRect = monitorInfo.rcMonitor;
    stateOut.fullScreen =
        windowRect.left <= monitorRect.left + 1 && windowRect.top <= monitorRect.top + 1 &&
        windowRect.right >= monitorRect.right - 1 && windowRect.bottom >= monitorRect.bottom - 1;
  }
}

} // namespace deskflow::input