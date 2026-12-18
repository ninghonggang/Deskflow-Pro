/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

namespace deskflow::platform {

//! Yields to the host UI/runtime while blocking (e.g. macOS main-thread clipboard fetch).
class IPlatformEventPump
{
public:
  virtual ~IPlatformEventPump() = default;

  virtual void pumpOnce(int milliseconds) = 0;
};

} // namespace deskflow::platform