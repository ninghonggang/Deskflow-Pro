/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/platform/IPlatformEventPump.h"

namespace deskflow::platform {

class NullPlatformEventPump final : public IPlatformEventPump
{
public:
  void pumpOnce(int milliseconds) override;
};

} // namespace deskflow::platform