/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include <memory>

namespace deskflow::server {

class IPlatformEventPump;
class IPlatformStartupPolicy;

std::unique_ptr<IPlatformEventPump> createDefaultServerEventPump();
std::unique_ptr<IPlatformStartupPolicy> createDefaultServerStartupPolicy();

} // namespace deskflow::server