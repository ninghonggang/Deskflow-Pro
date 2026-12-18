/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "server/platform/LibPortalPlatformStartupPolicy.h"

#include "server/InputFilter.h"
#include "server/PrimaryClient.h"

namespace deskflow::server {

void LibPortalPlatformStartupPolicy::onServerConstructed(
    InputFilter *inputFilter, PrimaryClient *primaryClient
)
{
  inputFilter->setPrimaryClient(primaryClient);
  primaryClient->enable();
}

void LibPortalPlatformStartupPolicy::onServerDestroying(InputFilter *inputFilter, PrimaryClient *primaryClient)
{
  primaryClient->disable();
  inputFilter->setPrimaryClient(nullptr);
}

} // namespace deskflow::server