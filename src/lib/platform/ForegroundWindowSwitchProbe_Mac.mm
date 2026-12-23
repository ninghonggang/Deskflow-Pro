/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/input/ForegroundWindowSwitchProbe.h"
#include "deskflow/input/MacWindowBounds.h"

#import <AppKit/AppKit.h>
#import <CoreGraphics/CoreGraphics.h>

#include <algorithm>
#include <cmath>

namespace {

NSScreen *screenContainingRect(NSRect rect)
{
  const NSPoint center = NSMakePoint(NSMidX(rect), NSMidY(rect));
  for (NSScreen *screen in [NSScreen screens]) {
    if (NSPointInRect(center, screen.frame)) {
      return screen;
    }
  }
  return [NSScreen mainScreen];
}

bool framesMatchWithinTolerance(NSRect a, NSRect b, CGFloat tolerance)
{
  return std::fabs(a.origin.x - b.origin.x) <= tolerance && std::fabs(a.origin.y - b.origin.y) <= tolerance &&
         std::fabs(NSMaxX(a) - NSMaxX(b)) <= tolerance && std::fabs(NSMaxY(a) - NSMaxY(b)) <= tolerance;
}

CGFloat cocoaGlobalMaxY()
{
  CGFloat maxY = 0;
  for (NSScreen *screen in [NSScreen screens]) {
    maxY = std::max(maxY, NSMaxY(screen.frame));
  }
  return maxY;
}

NSRect cgWindowBoundsToCocoaGlobal(CGFloat x, CGFloat y, CGFloat width, CGFloat height)
{
  const CGFloat maxY = cocoaGlobalMaxY();
  const CGFloat originY =
      static_cast<CGFloat>(deskflow::input::cgTopYToCocoaOriginY(y, height, maxY));
  return NSMakeRect(x, originY, width, height);
}

} // namespace

namespace deskflow::input {

void probeLocalForegroundForSwitch(ForegroundWindowState &stateOut)
{
  stateOut = ForegroundWindowState{};

  NSRunningApplication *frontApp = [[NSWorkspace sharedWorkspace] frontmostApplication];
  if (frontApp == nil) {
    return;
  }

  const pid_t frontPid = frontApp.processIdentifier;

  CFArrayRef windowInfo = CGWindowListCopyWindowInfo(
      kCGWindowListOptionOnScreenOnly | kCGWindowListExcludeDesktopElements, kCGNullWindowID
  );
  if (windowInfo == nullptr) {
    return;
  }

  NSDictionary *boundsDict = nil;
  const CFIndex count = CFArrayGetCount(windowInfo);
  for (CFIndex i = 0; i < count; ++i) {
    auto *info = const_cast<NSDictionary *>(static_cast<const NSDictionary *>(CFArrayGetValueAtIndex(windowInfo, i)));
    const auto layer = [info[(id)kCGWindowLayer] intValue];
    if (layer != 0) {
      continue;
    }
    if ([info[(id)kCGWindowOwnerPID] intValue] != frontPid) {
      continue;
    }
    const auto alpha = [info[(id)kCGWindowAlpha] doubleValue];
    if (alpha < 0.01) {
      continue;
    }
    boundsDict = info[(id)kCGWindowBounds];
    break;
  }

  if (boundsDict == nil) {
    CFRelease(windowInfo);
    return;
  }

  const CGFloat x = [boundsDict[@"X"] doubleValue];
  const CGFloat y = [boundsDict[@"Y"] doubleValue];
  const CGFloat width = [boundsDict[@"Width"] doubleValue];
  const CGFloat height = [boundsDict[@"Height"] doubleValue];
  CFRelease(windowInfo);

  if (width <= 0 || height <= 0) {
    return;
  }

  const NSRect windowFrame = cgWindowBoundsToCocoaGlobal(x, y, width, height);
  NSScreen *screen = screenContainingRect(windowFrame);
  if (screen == nil) {
    return;
  }

  const NSRect screenFrame = screen.frame;
  const NSRect visibleFrame = screen.visibleFrame;
  const CGFloat tolerance = 4.0;

  // Fullscreen covers the physical display; macOS "zoom" fills visibleFrame (below menu bar).
  // Do not treat large ordinary windows (e.g. big app or log panel) as maximized.
  if (framesMatchWithinTolerance(windowFrame, screenFrame, tolerance)) {
    stateOut.fullScreen = true;
  } else if (framesMatchWithinTolerance(windowFrame, visibleFrame, tolerance)) {
    stateOut.maximized = true;
  }
}

} // namespace deskflow::input