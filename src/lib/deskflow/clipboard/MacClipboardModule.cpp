/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/clipboard/MacClipboardModule.h"

#include "deskflow/IPlatformComputer.h"
#include "deskflow/clipboard/NullClipboardFilePort.h"
#include "deskflow/clipboard/PlatformClipboardModuleRegistry.h"
#include "deskflow/clipboard/PlatformComputerFilePort.h"

namespace deskflow::clipboard {

const char *MacClipboardModule::moduleId() const
{
  return "macos";
}

CapabilitySet MacClipboardModule::advertisedCapabilities() const
{
  return kLocalMacFileCapabilities;
}

bool MacClipboardModule::matchesHostPlatform() const
{
#if defined(__APPLE__)
  return true;
#else
  return false;
#endif
}

std::unique_ptr<IClipboardFilePort> MacClipboardModule::createFilePort(IPlatformComputer *computer) const
{
  if (computer == nullptr) {
    return std::make_unique<NullClipboardFilePort>();
  }
  return std::make_unique<PlatformComputerFilePort>(computer, kLocalMacFileCapabilities);
}

void registerMacClipboardModule()
{
  static MacClipboardModule module;
  PlatformClipboardModuleRegistry::instance().registerModule(&module);
}

} // namespace deskflow::clipboard