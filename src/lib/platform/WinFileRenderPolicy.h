/*
 * Deskflow-Pro — delayed CF_HDROP render contract (Windows).
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

namespace deskflow::platform::win {

//! `SetClipboardData(CF_HDROP)` is only valid while WM_RENDERFORMAT owns the clipboard or after `OpenClipboard` succeeded.
inline bool maySetClipboardDataForDelayedFileRender(bool insideWmRenderFormat, bool openClipboardSucceeded)
{
  return insideWmRenderFormat || openClipboardSucceeded;
}

//! WM_RENDERFORMAT must return without blocking when prefetch is still in flight.
inline bool shouldDeferDelayedRenderUntilStagingReady(bool stagingReady)
{
  return !stagingReady;
}

} // namespace deskflow::platform::win