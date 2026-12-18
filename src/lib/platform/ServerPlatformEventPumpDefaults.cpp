/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/platform/ServerPlatformDefaults.h"

#include "deskflow/platform/IPlatformEventPump.h"
#include "deskflow/platform/NullPlatformEventPump.h"
#include "platform/QtPlatformEventPump.h"

namespace deskflow::platform {

std::unique_ptr<IPlatformEventPump> createDefaultServerEventPump()
{
#if defined(__APPLE__)
  return std::make_unique<QtPlatformEventPump>();
#else
  return std::make_unique<NullPlatformEventPump>();
#endif
}

} // namespace deskflow::platform