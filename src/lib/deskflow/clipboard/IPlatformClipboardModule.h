/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/clipboard/CapabilityFlags.h"
#include "deskflow/clipboard/IClipboardFilePort.h"

#include <memory>

class IPlatformComputer;

namespace deskflow::clipboard {

//! Link-time clipboard platform module (Phase 1–2 static plugin).
class IPlatformClipboardModule
{
public:
  virtual ~IPlatformClipboardModule() = default;

  virtual const char *moduleId() const = 0;

  virtual CapabilitySet advertisedCapabilities() const = 0;

  //! True when this module should be selected on the running OS.
  virtual bool matchesHostPlatform() const = 0;

  //! Last-resort module when no platform implementation matches (see NullClipboardModule).
  virtual bool isFallback() const
  {
    return false;
  }

  virtual std::unique_ptr<IClipboardFilePort> createFilePort(IPlatformComputer *computer) const = 0;
};

} // namespace deskflow::clipboard