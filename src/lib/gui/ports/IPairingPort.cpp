/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "ports/IPairingPort.h"

#include "pairing/PairingModuleRegistry.h"

#include <QObject>

namespace deskflow::gui::ports {

deskflow::gui::pairing::LocalPairingInfo PairingStrategyPort::localInfo()
{
  deskflow::gui::pairing::ensurePairingModulesRegistered();
  auto *strategy = deskflow::gui::pairing::PairingModuleRegistry::instance().activeStrategy();
  if (!strategy) {
    return {};
  }
  return strategy->localPairingInfo();
}

deskflow::gui::pairing::PairingJoinResult PairingStrategyPort::join(
    const deskflow::gui::pairing::PairingJoinRequest &request
)
{
  deskflow::gui::pairing::ensurePairingModulesRegistered();
  auto *strategy = deskflow::gui::pairing::PairingModuleRegistry::instance().activeStrategy();
  if (!strategy) {
    return {.ok = false, .errorMessage = QObject::tr("配对模块不可用。")};
  }
  return strategy->joinPeer(request);
}

} // namespace deskflow::gui::ports