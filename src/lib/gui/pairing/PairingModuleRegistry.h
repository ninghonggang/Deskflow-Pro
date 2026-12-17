/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "pairing/IPairingStrategy.h"

#include <QString>
#include <vector>

namespace deskflow::gui::pairing {

class PairingModuleRegistry
{
public:
  static PairingModuleRegistry &instance();

  void ensureBuiltinModulesRegistered() const;
  void registerModule(IPairingStrategy *strategy);
  IPairingStrategy *activeStrategy() const;
  void setPreferredStrategyId(const QString &id);

private:
  PairingModuleRegistry() = default;

  mutable bool m_builtinsRegistered{false};
  std::vector<IPairingStrategy *> m_modules;
  QString m_preferredId = QStringLiteral("long-key");
};

void ensurePairingModulesRegistered();

} // namespace deskflow::gui::pairing