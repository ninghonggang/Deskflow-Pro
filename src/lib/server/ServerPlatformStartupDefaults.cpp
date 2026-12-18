/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/platform/ServerPlatformDefaults.h"

#include "deskflow/platform/IPlatformStartupPolicy.h"
#include "server/DefaultPlatformStartupPolicy.h"
#include "server/LibPortalPlatformStartupPolicy.h"

namespace deskflow::platform {

std::unique_ptr<IPlatformStartupPolicy> createDefaultServerStartupPolicy()
{
#if WINAPI_LIBPORTAL
  return std::make_unique<LibPortalPlatformStartupPolicy>();
#else
  return std::make_unique<DefaultPlatformStartupPolicy>();
#endif
}

} // namespace deskflow::platform