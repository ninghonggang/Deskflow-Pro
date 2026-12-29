/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "common/adapters/SettingsMeshGroupSource.h"

#include "common/Settings.h"
#include "common/adapters/QtLocalAddressProbe.h"
#include "common/adapters/SettingsLayoutStore.h"
#include "deskflow/mesh/MeshGroupRegistryBuilder.h"
#include "deskflow/pairing/PairingGroupKey.h"

namespace deskflow::common::adapters {

namespace {

void sanitizeLastPeerHostFromRecents(const deskflow::mesh::ILocalAddressProbe &probe)
{
  const auto current = Settings::value(Settings::Pairing::LastPeerHost).toString().trimmed();
  if (!current.isEmpty() && !probe.isLocalHost(current)) {
    return;
  }
  for (const auto &candidate : Settings::value(Settings::Client::RecentRemoteHosts).toStringList()) {
    const auto host = candidate.trimmed();
    if (host.isEmpty() || probe.isLocalHost(host)) {
      continue;
    }
    Settings::setValue(Settings::Pairing::LastPeerHost, host);
    Settings::setValue(Settings::Client::RemoteHost, host);
    qInfo("mesh pairing: corrected lastPeerHost to %s", qPrintable(host));
    return;
  }
}

void migrateLegacyPeerFromClientSettings(const deskflow::mesh::ILocalAddressProbe &probe)
{
  sanitizeLastPeerHostFromRecents(probe);
  if (!Settings::value(Settings::Pairing::LastPeerHost).toString().trimmed().isEmpty()) {
    return;
  }
  const auto remote = Settings::value(Settings::Client::RemoteHost).toString().trimmed();
  if (!remote.isEmpty()) {
    Settings::setValue(Settings::Pairing::LastPeerHost, remote);
    return;
  }
  const auto recent = Settings::value(Settings::Client::RecentRemoteHosts).toStringList();
  if (!recent.isEmpty()) {
    Settings::setValue(Settings::Pairing::LastPeerHost, recent.first());
  }
}

QString peerHostFromSettings()
{
  const auto paired = Settings::value(Settings::Pairing::LastPeerHost).toString().trimmed();
  if (!paired.isEmpty()) {
    return paired;
  }
  return Settings::value(Settings::Client::RemoteHost).toString().trimmed();
}

QString inferPeerScreenFromLayout(const QString &localScreenName)
{
  if (localScreenName.trimmed().isEmpty()) {
    return {};
  }
  const auto layout = SettingsLayoutStore().currentLayout();
  if (!layout.has_value()) {
    return {};
  }
  for (const auto &placement : layout->placements) {
    const auto name = placement.hostComputerName.trimmed();
    if (name.isEmpty() || name.compare(localScreenName, Qt::CaseInsensitive) == 0) {
      continue;
    }
    return name;
  }
  return {};
}

} // namespace

void SettingsMeshGroupSource::migrateLegacyMeshSettings()
{
  static const QtLocalAddressProbe kProbe;
  migrateLegacyPeerFromClientSettings(kProbe);

  const bool pairedGroup = deskflow::pairing::hasConfiguredGroupKey();
  if (pairedGroup && !Settings::value(Settings::Pairing::SymmetricMeshEnabled).isValid()) {
    Settings::setValue(Settings::Pairing::SymmetricMeshEnabled, true);
  }
}

deskflow::mesh::MeshGroupSnapshot SettingsMeshGroupSource::loadSnapshot()
{
  deskflow::mesh::MeshGroupSnapshot snapshot;
  snapshot.localScreenName = Settings::value(Settings::Core::ComputerName).toString().trimmed();
  snapshot.peerHost = peerHostFromSettings();
  snapshot.peerScreenName = Settings::value(Settings::Pairing::LastPeerScreenName).toString().trimmed();
  if (snapshot.peerScreenName.isEmpty() && !snapshot.peerHost.isEmpty()) {
    snapshot.peerScreenName = inferPeerScreenFromLayout(snapshot.localScreenName);
    if (!snapshot.peerScreenName.isEmpty()) {
      Settings::setValue(Settings::Pairing::LastPeerScreenName, snapshot.peerScreenName);
      Settings::save(false);
      qInfo("mesh pairing: inferred lastPeerScreenName %s from layout", qPrintable(snapshot.peerScreenName));
    }
  }
  snapshot.recentRemoteHosts = Settings::value(Settings::Client::RecentRemoteHosts).toStringList();
  return snapshot;
}

deskflow::mesh::StaticNodeRegistry SettingsMeshGroupSource::buildRegistry(const deskflow::mesh::ILocalAddressProbe &probe)
{
  return deskflow::mesh::MeshGroupRegistryBuilder::buildFromSnapshot(loadSnapshot(), probe);
}

deskflow::mesh::MeshGroupConfigView SettingsMeshGroupSource::loadConfigView(const deskflow::mesh::ILocalAddressProbe &probe)
{
  std::optional<bool> symmetricMeshEnabled;
  const auto meshFlag = Settings::value(Settings::Pairing::SymmetricMeshEnabled);
  if (meshFlag.isValid()) {
    symmetricMeshEnabled = meshFlag.toBool();
  }
  return deskflow::mesh::MeshGroupConfigView{
      symmetricMeshEnabled,
      deskflow::pairing::hasConfiguredGroupKey(),
      buildRegistry(probe),
  };
}

QString SettingsMeshGroupSource::connectionStrategyId(bool defaultSymmetricWhenEmpty)
{
  const auto stored = Settings::value(Settings::Pairing::MeshConnectionStrategyId).toString();
  if (!stored.isEmpty()) {
    return stored;
  }
  return defaultSymmetricWhenEmpty ? QStringLiteral("symmetric-listen-dial") : QStringLiteral("star-hub");
}

} // namespace deskflow::common::adapters