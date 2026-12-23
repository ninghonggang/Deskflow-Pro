/*
 * Deskflow-Pro — CGWindow top-left to Cocoa bottom-left Y (testable)
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

namespace deskflow::input {

/** Convert CGWindowBounds Y (top-down global) to Cocoa `NSRect.origin.y` (bottom-up global). */
inline double cgTopYToCocoaOriginY(double cgY, double height, double cocoaGlobalMaxY)
{
  return cocoaGlobalMaxY - cgY - height;
}

} // namespace deskflow::input