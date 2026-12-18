/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/platform/IPlatformStartupPolicy.h"

namespace deskflow::platform {

class LibPortalPlatformStartupPolicy final : public IPlatformStartupPolicy
{
public:
  void onServerConstructed(InputFilter *inputFilter, PrimaryClient *primaryClient) override;

  void onServerDestroying(InputFilter *inputFilter, PrimaryClient *primaryClient) override;
};

} // namespace deskflow::platform