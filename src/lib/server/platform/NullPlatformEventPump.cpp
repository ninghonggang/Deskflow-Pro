/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "server/platform/NullPlatformEventPump.h"

#include <algorithm>
#include <chrono>
#include <thread>

namespace deskflow::server {

void NullPlatformEventPump::pumpOnce(int milliseconds)
{
  const int ms = std::max(1, std::min(milliseconds, 5));
  std::this_thread::sleep_for(std::chrono::milliseconds(ms));
}

} // namespace deskflow::server