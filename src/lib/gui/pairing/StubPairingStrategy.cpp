/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "pairing/StubPairingStrategy.h"

#include "pairing/PairingModuleRegistry.h"

#include "common/Settings.h"

#include <QObject>

namespace deskflow::gui::pairing {

QString StubPairingStrategy::strategyId() const
{
  return QStringLiteral("stub-manual");
}

LocalPairingInfo StubPairingStrategy::localPairingInfo()
{
  LocalPairingInfo info;
  info.screenName = Settings::value(Settings::Core::ComputerName).toString();
  info.groupKeyDisplay.clear();
  info.keyGenerated = false;
  return info;
}

PairingJoinResult StubPairingStrategy::joinPeer(const PairingJoinRequest &request)
{
  PairingJoinResult result;
  if (request.peerAddress.trimmed().isEmpty()) {
    result.errorMessage = QObject::tr("请填写对端地址。");
    return result;
  }
  Settings::setValue(Settings::Client::RemoteHost, request.peerAddress.trimmed());
  Settings::setValue(Settings::Pairing::StrategyId, strategyId());
  Settings::save();
  result.ok = true;
  result.remoteHost = request.peerAddress.trimmed();
  return result;
}

namespace {
StubPairingStrategy kStubStrategy;
}

void registerStubPairingStrategy()
{
  PairingModuleRegistry::instance().registerModule(&kStubStrategy);
}

} // namespace deskflow::gui::pairing