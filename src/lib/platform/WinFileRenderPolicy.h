/*
 * Deskflow-Pro — delayed CF_HDROP render contract (Windows).
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

namespace deskflow::platform::win {

//! Documented Win32 contract (compile-time guard in call sites / unit tests; not a runtime security boundary).
//! `SetClipboardData(CF_HDROP)` is only valid while WM_RENDERFORMAT owns the clipboard or after `OpenClipboard` succeeded.
inline bool maySetClipboardDataForDelayedFileRender(bool insideWmRenderFormat, bool openClipboardSucceeded)
{
  return insideWmRenderFormat || openClipboardSucceeded;
}

//! WM_RENDERFORMAT must return without blocking while async paste prefetch (CFET) is in flight.
inline bool shouldDeferDelayedRenderUntilStagingReady(bool stagingReady)
{
  return !stagingReady;
}

} // namespace deskflow::platform::win