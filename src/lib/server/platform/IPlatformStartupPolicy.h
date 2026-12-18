/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

class InputFilter;
class PrimaryClient;

namespace deskflow::server {

//! Primary client + input filter enable/disable ordering for platform backends.
class IPlatformStartupPolicy
{
public:
  virtual ~IPlatformStartupPolicy() = default;

  virtual void onServerConstructed(InputFilter *inputFilter, PrimaryClient *primaryClient) = 0;

  virtual void onServerDestroying(InputFilter *inputFilter, PrimaryClient *primaryClient) = 0;
};

} // namespace deskflow::server