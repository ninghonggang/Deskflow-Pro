/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/clipboard/IPlatformClipboardModule.h"

namespace deskflow::clipboard {

//! Fallback module: always available, no file clipboard features.
class NullClipboardModule final : public IPlatformClipboardModule
{
public:
  const char *moduleId() const override
  {
    return "null";
  }

  CapabilitySet advertisedCapabilities() const override
  {
    return 0;
  }

  bool matchesHostPlatform() const override
  {
    return true;
  }

  bool isFallback() const override
  {
    return true;
  }

  std::unique_ptr<IClipboardFilePort> createFilePort(IPlatformComputer *) const override;
};

void registerNullClipboardModule();

} // namespace deskflow::clipboard