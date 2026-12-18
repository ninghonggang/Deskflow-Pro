/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/clipboard/WinClipboardModule.h"

#include "deskflow/IPlatformComputer.h"
#include "deskflow/clipboard/NullClipboardFilePort.h"
#include "deskflow/clipboard/PlatformClipboardModuleRegistry.h"
#if defined(WIN32)
#include "platform/MSWindowsClipboardFileAdapter.h"
#endif

namespace deskflow::clipboard {

const char *WinClipboardModule::moduleId() const
{
  return "windows";
}

CapabilitySet WinClipboardModule::advertisedCapabilities() const
{
  return kLocalWinFileCapabilities;
}

bool WinClipboardModule::matchesHostPlatform() const
{
#if defined(WIN32)
  return true;
#else
  return false;
#endif
}

std::unique_ptr<IClipboardFilePort> WinClipboardModule::createFilePort(IPlatformComputer *computer) const
{
  if (computer == nullptr) {
    return std::make_unique<NullClipboardFilePort>();
  }
#if defined(WIN32)
  return createMSWindowsClipboardFilePort(computer);
#else
  (void)computer;
  return std::make_unique<NullClipboardFilePort>();
#endif
}

void registerWinClipboardModule()
{
  static WinClipboardModule module;
  PlatformClipboardModuleRegistry::instance().registerModule(&module);
}

} // namespace deskflow::clipboard