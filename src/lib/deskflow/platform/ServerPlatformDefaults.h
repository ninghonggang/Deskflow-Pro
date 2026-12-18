/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include <memory>

namespace deskflow::platform {

class IPlatformEventPump;
class IPlatformStartupPolicy;

//! Event pump factory (implemented in platform lib).
std::unique_ptr<IPlatformEventPump> createDefaultServerEventPump();

//! Startup order factory (implemented in server lib).
std::unique_ptr<IPlatformStartupPolicy> createDefaultServerStartupPolicy();

} // namespace deskflow::platform