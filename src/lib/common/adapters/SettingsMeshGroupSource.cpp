/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "common/adapters/SettingsMeshGroupSource.h"

#include "common/Settings.h"
#include "common/adapters/QtLocalAddressProbe.h"
#include "common/adapters/SettingsLayoutStore.h"
#include "common/adapters/SettingsPeerEndpointStore.h"
#include "deskflow/mesh/MeshGroupRegistryBuilder.h"
#include "deskflow/pairing/PairingGroupKey.h"

namespace deskflow::common::adapters {

namespace {

void sanitizeLastPeerHostFromRecents(const deskflow::mesh::ILocalAddressProbe &probe)
{
  auto &store = peerEndpointStore();
  const auto snap = store.snapshot();
  if (!snap.lastPeerHost.isEmpty() && !probe.isLocalHost(snap.lastPeerHost)) {
    return;
  }
  for (const auto &candidate : snap.recentRemoteHosts) {
    const auto host = candidate.trimmed();
    if (host.isEmpty() || probe.isLocalHost(host)) {
      continue;
    }
    store.setLastPeerHostAndRecents(host);
    store.save(false);
    qInfo("mesh pairing: corrected lastPeerHost to %s", qPrintable(host));
    return;
  }
}

void migrateLegacyPeerFromClientSettings(const deskflow::mesh::ILocalAddressProbe &probe)
{
  sanitizeLastPeerHostFromRecents(probe);
  auto &store = peerEndpointStore();
  if (!store.snapshot().lastPeerHost.isEmpty()) {
    return;
  }
  const auto remote = store.snapshot().clientRemoteHost;
  if (!remote.isEmpty()) {
    store.setLastPeerHostAndRecents(remote);
    store.save(false);
    return;
  }
  const auto recent = store.snapshot().recentRemoteHosts;
  if (!recent.isEmpty()) {
    store.setLastPeerHostAndRecents(recent.first());
    store.save(false);
  }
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
  const auto peerSnap = peerEndpointStore().snapshot();
  deskflow::mesh::MeshGroupSnapshot snapshot;
  snapshot.localScreenName = peerSnap.localScreenName;
  snapshot.peerHost = peerSnap.effectivePeerHost();
  snapshot.peerScreenName = peerSnap.lastPeerScreenName;
  if (snapshot.peerScreenName.isEmpty() && !snapshot.peerHost.isEmpty()) {
    snapshot.peerScreenName = inferPeerScreenFromLayout(snapshot.localScreenName);
    if (!snapshot.peerScreenName.isEmpty()) {
      auto &store = peerEndpointStore();
      store.setLastPeerScreenName(snapshot.peerScreenName);
      store.save(false);
      qInfo("mesh pairing: inferred lastPeerScreenName %s from layout", qPrintable(snapshot.peerScreenName));
    }
  }
  snapshot.recentRemoteHosts = peerSnap.recentRemoteHosts;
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