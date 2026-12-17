/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/clipboard/NullClipboardModule.h"

#include "deskflow/clipboard/NullClipboardFilePort.h"
#include "deskflow/clipboard/PlatformClipboardModuleRegistry.h"

namespace deskflow::clipboard {

std::unique_ptr<IClipboardFilePort> NullClipboardModule::createFilePort(IPlatformComputer *) const
{
  return std::make_unique<NullClipboardFilePort>();
}

void registerNullClipboardModule()
{
  static NullClipboardModule module;
  PlatformClipboardModuleRegistry::instance().registerModule(&module);
}

} // namespace deskflow::clipboard