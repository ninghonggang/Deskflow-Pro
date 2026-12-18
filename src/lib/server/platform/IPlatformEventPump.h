/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

namespace deskflow::server {

//! Yields to the host UI/runtime while blocking (e.g. macOS main-thread clipboard fetch).
class IPlatformEventPump
{
public:
  virtual ~IPlatformEventPump() = default;

  //! Process pending host events or sleep up to \p milliseconds.
  virtual void pumpOnce(int milliseconds) = 0;
};

} // namespace deskflow::server