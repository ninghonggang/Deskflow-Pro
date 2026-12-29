/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

namespace deskflow::server {

//! True when notifyInputMayPaste cancelled a pending mouse-idle clipboard sync timer (B-1).
inline bool clipboardIdleSyncShouldRescheduleAfterPasteNotify(const bool cancelledPendingIdleSyncTimer)
{
  return cancelledPendingIdleSyncTimer;
}

} // namespace deskflow::server