/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/clipboard/PlatformClipboardModule.h"

#include "deskflow/clipboard/PlatformClipboardModuleRegistry.h"

namespace deskflow::clipboard {

CapabilitySet PlatformClipboardModule::localFileCapabilities()
{
  registerBuiltinClipboardModules();
  return PlatformClipboardModuleRegistry::instance().activeCapabilities();
}

std::unique_ptr<IClipboardFilePort> PlatformClipboardModule::createFilePort(IPlatformComputer *computer)
{
  registerBuiltinClipboardModules();
  return PlatformClipboardModuleRegistry::instance().createSafeFilePort(computer);
}

} // namespace deskflow::clipboard