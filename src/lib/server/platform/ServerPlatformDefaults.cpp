/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "server/platform/ServerPlatformDefaults.h"

#include "server/platform/DefaultPlatformStartupPolicy.h"
#include "server/platform/IPlatformEventPump.h"
#include "server/platform/IPlatformStartupPolicy.h"
#include "server/platform/LibPortalPlatformStartupPolicy.h"
#include "server/platform/NullPlatformEventPump.h"
#include "server/platform/QtPlatformEventPump.h"

namespace deskflow::server {

std::unique_ptr<IPlatformEventPump> createDefaultServerEventPump()
{
#if defined(__APPLE__)
  return std::make_unique<QtPlatformEventPump>();
#else
  return std::make_unique<NullPlatformEventPump>();
#endif
}

std::unique_ptr<IPlatformStartupPolicy> createDefaultServerStartupPolicy()
{
#if WINAPI_LIBPORTAL
  return std::make_unique<LibPortalPlatformStartupPolicy>();
#else
  return std::make_unique<DefaultPlatformStartupPolicy>();
#endif
}

} // namespace deskflow::server