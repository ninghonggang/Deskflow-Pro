/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/input/ForegroundWindowSwitchProbe.h"

#import <AppKit/AppKit.h>
#import <CoreGraphics/CoreGraphics.h>

namespace deskflow::input {

void probeLocalForegroundForSwitch(ForegroundWindowState &stateOut)
{
  stateOut = ForegroundWindowState{};

  CFArrayRef windowInfo = CGWindowListCopyWindowInfo(
      kCGWindowListOptionOnScreenOnly | kCGWindowListExcludeDesktopElements, kCGNullWindowID
  );
  if (windowInfo == nullptr) {
    return;
  }

  NSDictionary *frontWindow = nil;
  const CFIndex count = CFArrayGetCount(windowInfo);
  for (CFIndex i = 0; i < count; ++i) {
    auto *info = const_cast<NSDictionary *>(static_cast<const NSDictionary *>(CFArrayGetValueAtIndex(windowInfo, i)));
    const auto layer = [info[(id)kCGWindowLayer] intValue];
    if (layer != 0) {
      continue;
    }
    const auto alpha = [info[(id)kCGWindowAlpha] doubleValue];
    if (alpha < 0.01) {
      continue;
    }
    frontWindow = info;
    break;
  }

  if (frontWindow == nil) {
    CFRelease(windowInfo);
    return;
  }

  const NSDictionary *bounds = frontWindow[(id)kCGWindowBounds];
  if (bounds == nil) {
    CFRelease(windowInfo);
    return;
  }

  const CGFloat width = [bounds[@"Width"] doubleValue];
  const CGFloat height = [bounds[@"Height"] doubleValue];
  const NSScreen *screen = [NSScreen mainScreen];
  if (screen == nil) {
    CFRelease(windowInfo);
    return;
  }

  const NSRect frame = [screen frame];
  const double screenW = frame.size.width;
  const double screenH = frame.size.height;
  const double tolerance = 2.0;

  if (width + tolerance >= screenW && height + tolerance >= screenH) {
    stateOut.fullScreen = true;
  } else if (width + tolerance >= screenW * 0.9 && height + tolerance >= screenH * 0.85) {
    stateOut.maximized = true;
  }

  CFRelease(windowInfo);
}

} // namespace deskflow::input