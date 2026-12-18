/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/platform/IPlatformEventPump.h"

namespace deskflow::platform {

#if defined(__APPLE__)

class QtPlatformEventPump final : public IPlatformEventPump
{
public:
  void pumpOnce(int milliseconds) override;
};

#endif

} // namespace deskflow::platform