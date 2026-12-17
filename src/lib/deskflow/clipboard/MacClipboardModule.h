/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/clipboard/IPlatformClipboardModule.h"

namespace deskflow::clipboard {

class MacClipboardModule final : public IPlatformClipboardModule
{
public:
  const char *moduleId() const override;
  CapabilitySet advertisedCapabilities() const override;
  bool matchesHostPlatform() const override;
  std::unique_ptr<IClipboardFilePort> createFilePort(IPlatformComputer *computer) const override;
};

void registerMacClipboardModule();

} // namespace deskflow::clipboard