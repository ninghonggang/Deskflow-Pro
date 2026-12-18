/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/clipboard/CapabilityFlags.h"
#include "deskflow/clipboard/IClipboardFilePort.h"
#include "deskflow/clipboard/IPlatformClipboardModule.h"

#include <memory>
#include <mutex> // std::once_flag
#include <vector>

class IPlatformComputer;

namespace deskflow::clipboard {

class PlatformClipboardModuleRegistry
{
public:
  static PlatformClipboardModuleRegistry &instance();

  void registerModule(const IPlatformClipboardModule *module);

  //! Ensures built-in modules are registered once.
  void ensureBuiltinModulesRegistered() const;

  const IPlatformClipboardModule *activeModule() const;

  CapabilitySet activeCapabilities() const;

  //! Never returns nullptr port; uses null module on failure.
  std::unique_ptr<IClipboardFilePort> createFilePort(IPlatformComputer *computer) const;

  //! Outer safe wrapper — failures stay inside the port boundary.
  std::unique_ptr<IClipboardFilePort> createSafeFilePort(IPlatformComputer *computer) const;

private:
  PlatformClipboardModuleRegistry() = default;

  const IPlatformClipboardModule *selectModule() const;

  mutable std::once_flag m_builtinOnce;
  std::vector<const IPlatformClipboardModule *> m_modules;
};

void registerBuiltinClipboardModules();

} // namespace deskflow::clipboard