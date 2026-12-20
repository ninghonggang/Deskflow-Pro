/*
 * Deskflow-Pro — X11 foreground fullscreen/maximized (D-04 Linux)
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/input/ForegroundWindowSwitchProbe.h"

#include <X11/Xatom.h>
#include <X11/Xlib.h>

namespace deskflow::input {

void probeLocalForegroundForSwitch(ForegroundWindowState &stateOut)
{
  stateOut = ForegroundWindowState{};

  Display *display = XOpenDisplay(nullptr);
  if (display == nullptr) {
    return;
  }

  Window focused = None;
  int revert = 0;
  XGetInputFocus(display, &focused, &revert);
  if (focused == None || focused == PointerRoot) {
    return;
  }

  Atom wmState = XInternAtom(display, "_NET_WM_STATE", False);
  Atom wmStateFullscreen = XInternAtom(display, "_NET_WM_STATE_FULLSCREEN", False);
  Atom wmStateMaximizedVert = XInternAtom(display, "_NET_WM_STATE_MAXIMIZED_VERT", False);

  Atom actualType = None;
  int actualFormat = 0;
  unsigned long itemCount = 0;
  unsigned long bytesAfter = 0;
  unsigned char *prop = nullptr;
  if (XGetWindowProperty(
          display, focused, wmState, 0, 1024, False, XA_ATOM, &actualType, &actualFormat, &itemCount, &bytesAfter,
          &prop
      ) == Success &&
      prop != nullptr && actualType == XA_ATOM) {
  const auto *atoms = reinterpret_cast<Atom *>(prop);
    for (unsigned long i = 0; i < itemCount; ++i) {
      if (atoms[i] == wmStateFullscreen) {
        stateOut.fullScreen = true;
      }
      if (atoms[i] == wmStateMaximizedVert) {
        stateOut.maximized = true;
      }
    }
    XFree(prop);
  }
  XCloseDisplay(display);
}

} // namespace deskflow::input