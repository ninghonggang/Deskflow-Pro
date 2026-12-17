/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "pairing/PairingModuleRegistry.h"

#include "pairing/LongKeyPairingStrategy.h"
#include "pairing/StubPairingStrategy.h"

#include "common/Settings.h"

namespace deskflow::gui::pairing {

PairingModuleRegistry &PairingModuleRegistry::instance()
{
  static PairingModuleRegistry registry;
  return registry;
}

void ensurePairingModulesRegistered()
{
  PairingModuleRegistry::instance().ensureBuiltinModulesRegistered();
}

void PairingModuleRegistry::ensureBuiltinModulesRegistered() const
{
  if (m_builtinsRegistered) {
    return;
  }
  m_builtinsRegistered = true;
  registerLongKeyPairingStrategy();
  registerStubPairingStrategy();
}

void PairingModuleRegistry::registerModule(IPairingStrategy *strategy)
{
  if (!strategy) {
    return;
  }
  for (const auto *existing : m_modules) {
    if (existing && existing->strategyId() == strategy->strategyId()) {
      return;
    }
  }
  m_modules.push_back(strategy);
}

void PairingModuleRegistry::setPreferredStrategyId(const QString &id)
{
  m_preferredId = id;
}

IPairingStrategy *PairingModuleRegistry::activeStrategy() const
{
  ensureBuiltinModulesRegistered();
  const auto stored = Settings::value(Settings::Pairing::StrategyId).toString();
  const QString &want = stored.isEmpty() ? m_preferredId : stored;

  for (auto *module : m_modules) {
    if (module && module->strategyId() == want) {
      return module;
    }
  }
  for (auto *module : m_modules) {
    if (module && module->strategyId() == m_preferredId) {
      return module;
    }
  }
  return m_modules.empty() ? nullptr : m_modules.front();
}

} // namespace deskflow::gui::pairing