/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "common/adapters/SettingsPeerEndpointStore.h"

#include "common/Settings.h"

namespace deskflow::common::adapters {

deskflow::pairing::PeerEndpointSnapshot SettingsPeerEndpointStore::snapshot() const
{
  deskflow::pairing::PeerEndpointSnapshot out;
  out.localScreenName = Settings::value(Settings::Core::ComputerName).toString().trimmed();
  out.lastPeerHost = Settings::value(Settings::Pairing::LastPeerHost).toString().trimmed();
  out.lastPeerScreenName = Settings::value(Settings::Pairing::LastPeerScreenName).toString().trimmed();
  out.lastPeerStableId = Settings::value(Settings::Pairing::LastPeerStableId).toString().trimmed();
  out.clientRemoteHost = Settings::value(Settings::Client::RemoteHost).toString().trimmed();
  out.recentRemoteHosts = Settings::value(Settings::Client::RecentRemoteHosts).toStringList();
  return out;
}

void SettingsPeerEndpointStore::setLastPeerScreenName(const QString &screenName)
{
  Settings::setValue(Settings::Pairing::LastPeerScreenName, screenName.trimmed());
}

void SettingsPeerEndpointStore::setLastPeerHostAndRecents(const QString &host)
{
  const QString trimmedHost = host.trimmed();
  Settings::setValue(Settings::Pairing::LastPeerHost, trimmedHost);
  Settings::setValue(Settings::Client::RemoteHost, trimmedHost);
  QStringList recent = Settings::value(Settings::Client::RecentRemoteHosts).toStringList();
  recent.removeAll(trimmedHost);
  recent.prepend(trimmedHost);
  while (recent.size() > 8) {
    recent.removeLast();
  }
  Settings::setValue(Settings::Client::RecentRemoteHosts, recent);
}

void SettingsPeerEndpointStore::setLastPeerStableId(const QString &stableId)
{
  Settings::setValue(Settings::Pairing::LastPeerStableId, stableId.trimmed());
}

void SettingsPeerEndpointStore::save(bool synchronous)
{
  Settings::save(synchronous);
}

deskflow::pairing::IPeerEndpointStore &peerEndpointStore()
{
  static SettingsPeerEndpointStore kStore;
  return kStore;
}

} // namespace deskflow::common::adapters