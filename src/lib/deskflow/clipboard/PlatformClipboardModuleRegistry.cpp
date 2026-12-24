/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/clipboard/PlatformClipboardModuleRegistry.h"

#include "base/Log.h"
#include "deskflow/clipboard/MacClipboardModule.h"
#include "deskflow/clipboard/NullClipboardModule.h"
#include "deskflow/clipboard/NullClipboardFilePort.h"
#include "deskflow/clipboard/SafeClipboardFilePort.h"
#include "deskflow/clipboard/WinClipboardModule.h"

namespace deskflow::clipboard {

PlatformClipboardModuleRegistry &PlatformClipboardModuleRegistry::instance()
{
  static PlatformClipboardModuleRegistry registry;
  return registry;
}

void registerBuiltinClipboardModules()
{
  PlatformClipboardModuleRegistry::instance().ensureBuiltinModulesRegistered();
}

void PlatformClipboardModuleRegistry::ensureBuiltinModulesRegistered() const
{
  std::call_once(m_builtinOnce, []() {
    registerMacClipboardModule();
    registerWinClipboardModule();
    registerNullClipboardModule();
  });
}

void PlatformClipboardModuleRegistry::registerModule(const IPlatformClipboardModule *module)
{
  if (module == nullptr) {
    return;
  }
  for (const auto *existing : m_modules) {
    if (existing == module) {
      return;
    }
  }
  m_modules.push_back(module);
}

const IPlatformClipboardModule *PlatformClipboardModuleRegistry::selectModule() const
{
  const IPlatformClipboardModule *fallback = nullptr;
  for (const auto *module : m_modules) {
    if (module->isFallback()) {
      fallback = module;
    }
    if (module->matchesHostPlatform() && module->advertisedCapabilities() != 0) {
      return module;
    }
  }
  return fallback != nullptr ? fallback : (m_modules.empty() ? nullptr : m_modules.back());
}

const IPlatformClipboardModule *PlatformClipboardModuleRegistry::activeModule() const
{
  ensureBuiltinModulesRegistered();
  return selectModule();
}

CapabilitySet PlatformClipboardModuleRegistry::activeCapabilities() const
{
  const auto *module = activeModule();
  if (module == nullptr) {
    return 0;
  }
  return module->advertisedCapabilities();
}

static bool hostExpectsNativeClipboardFileModule()
{
#if defined(__APPLE__)
  return true;
#elif defined(_WIN32)
  return true;
#else
  return false;
#endif
}

std::unique_ptr<IClipboardFilePort> PlatformClipboardModuleRegistry::createFilePort(IPlatformComputer *computer) const
{
  ensureBuiltinModulesRegistered();
  const auto *module = selectModule();
  if (module == nullptr) {
    LOG_ERR("clipboard module: no modules registered");
    return std::make_unique<NullClipboardFilePort>();
  }
  if (hostExpectsNativeClipboardFileModule() && module->isFallback()) {
    LOG_ERR("clipboard module: host OS requires native file port but only fallback module %s is active", module->moduleId());
  }
  auto port = module->createFilePort(computer);
  if (port == nullptr) {
    if (module->isFallback()) {
      LOG_WARN("clipboard module: fallback module %s returned null port", module->moduleId());
    } else {
      LOG_ERR("clipboard module: module %s returned null port", module->moduleId());
    }
    return std::make_unique<NullClipboardFilePort>();
  }
  return port;
}

std::unique_ptr<IClipboardFilePort> PlatformClipboardModuleRegistry::createSafeFilePort(IPlatformComputer *computer) const
{
  auto inner = createFilePort(computer);
  return std::make_unique<SafeClipboardFilePort>(std::move(inner));
}

} // namespace deskflow::clipboard