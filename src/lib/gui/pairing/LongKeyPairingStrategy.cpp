/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "pairing/LongKeyPairingStrategy.h"

#include "pairing/PairingKeyFormat.h"
#include "pairing/PairingModuleRegistry.h"

#include "common/Settings.h"
#include "common/adapters/SettingsPeerEndpointStore.h"

#include <QByteArray>
#include <QObject>
#include <QRandomGenerator>
namespace deskflow::gui::pairing {

QString LongKeyPairingStrategy::strategyId() const
{
  return QStringLiteral("long-key");
}

QString LongKeyPairingStrategy::generateGroupKey()
{
  QByteArray bytes;
  bytes.resize(PairingKeyFormat::kRawKeyBytes);
  auto *rng = QRandomGenerator::global();
  for (int i = 0; i < bytes.size(); ++i) {
    bytes[i] = static_cast<char>(rng->bounded(256));
  }
  return QString::fromLatin1(bytes.toBase64(QByteArray::Base64UrlEncoding | QByteArray::OmitTrailingEquals));
}

QString LongKeyPairingStrategy::ensureLocalGroupKey()
{
  auto stored = Settings::value(Settings::Pairing::GroupKey).toString();
  const auto normalized = PairingKeyFormat::normalizeUserKey(stored);
  if (PairingKeyFormat::isWellFormed(normalized)) {
    if (normalized != stored) {
      Settings::setValue(Settings::Pairing::GroupKey, normalized);
    }
    return normalized;
  }
  const auto fresh = generateGroupKey();
  Settings::setValue(Settings::Pairing::GroupKey, fresh);
  Settings::setValue(Settings::Pairing::StrategyId, strategyId());
  Settings::save();
  return fresh;
}

LocalPairingInfo LongKeyPairingStrategy::localPairingInfo()
{
  LocalPairingInfo info;
  info.screenName = Settings::value(Settings::Core::ComputerName).toString();
  if (info.screenName.isEmpty()) {
    info.screenName = QObject::tr("本机");
  }
  const auto key = ensureLocalGroupKey();
  info.groupKeyDisplay = PairingKeyFormat::formatForDisplay(key);
  info.keyGenerated = true;
  return info;
}

PairingJoinResult LongKeyPairingStrategy::joinPeer(const PairingJoinRequest &request)
{
  PairingJoinResult result;
  const auto key = PairingKeyFormat::normalizeUserKey(request.pastedKey);
  if (!PairingKeyFormat::isWellFormed(key)) {
    result.errorMessage = QObject::tr("安全密钥格式无效，请从对端复制完整密钥。");
    return result;
  }
  if (request.peerScreenName.trimmed().isEmpty()) {
    result.errorMessage = QObject::tr("请填写对端的屏幕/计算机名。");
    return result;
  }
  if (request.peerAddress.trimmed().isEmpty()) {
    result.errorMessage = QObject::tr("请填写对端地址（IP 或主机名）。");
    return result;
  }

  Settings::setValue(Settings::Pairing::GroupKey, key);
  {
    auto &store = deskflow::common::adapters::peerEndpointStore();
    store.setLastPeerScreenName(request.peerScreenName.trimmed());
    store.setLastPeerHostAndRecents(request.peerAddress.trimmed());
  }
  Settings::setValue(Settings::Pairing::StrategyId, strategyId());
  if (!Settings::value(Settings::Pairing::SymmetricMeshEnabled).isValid()) {
    Settings::setValue(Settings::Pairing::SymmetricMeshEnabled, true);
  }
  Settings::save();

  result.ok = true;
  result.remoteHost = request.peerAddress.trimmed();
  return result;
}

namespace {
LongKeyPairingStrategy kLongKeyStrategy;
}

void registerLongKeyPairingStrategy()
{
  PairingModuleRegistry::instance().registerModule(&kLongKeyStrategy);
}

} // namespace deskflow::gui::pairing