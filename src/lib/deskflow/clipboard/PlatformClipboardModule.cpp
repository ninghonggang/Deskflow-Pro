/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/clipboard/PlatformClipboardModule.h"

#include "deskflow/clipboard/NullClipboardFilePort.h"
#include "deskflow/clipboard/PlatformComputerFilePort.h"

namespace deskflow::clipboard {

CapabilitySet PlatformClipboardModule::localFileCapabilities()
{
#if defined(__APPLE__)
  return kLocalMacFileCapabilities;
#elif defined(WIN32)
  return kLocalWinFileCapabilities;
#else
  return 0;
#endif
}

std::unique_ptr<IClipboardFilePort> PlatformClipboardModule::createFilePort(IPlatformComputer *computer)
{
  const CapabilitySet caps = localFileCapabilities();
  if (caps == 0 || computer == nullptr) {
    return std::make_unique<NullClipboardFilePort>();
  }
  return std::make_unique<PlatformComputerFilePort>(computer, caps);
}

} // namespace deskflow::clipboard