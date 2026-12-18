/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "server/platform/DefaultPlatformStartupPolicy.h"

#include "server/InputFilter.h"
#include "server/PrimaryClient.h"

namespace deskflow::server {

void DefaultPlatformStartupPolicy::onServerConstructed(
    InputFilter *inputFilter, PrimaryClient *primaryClient
)
{
  primaryClient->enable();
  inputFilter->setPrimaryClient(primaryClient);
}

void DefaultPlatformStartupPolicy::onServerDestroying(InputFilter *inputFilter, PrimaryClient *primaryClient)
{
  inputFilter->setPrimaryClient(nullptr);
  primaryClient->disable();
}

} // namespace deskflow::server