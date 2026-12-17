/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/mesh/MeshGroupRegistryBuilder.h"

#include "common/Settings.h"
#include "deskflow/pairing/PairingGroupKey.h"

namespace deskflow::mesh {

namespace {

void migrateLegacyPeerFromClientSettings()
{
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

QString peerHost()
{
  const auto paired = Settings::value(Settings::Pairing::LastPeerHost).toString().trimmed();
  if (!paired.isEmpty()) {
    return paired;
  }
  return Settings::value(Settings::Client::RemoteHost).toString().trimmed();
}

QString peerScreen()
{
  const auto paired = Settings::value(Settings::Pairing::LastPeerScreenName).toString().trimmed();
  if (!paired.isEmpty()) {
    return paired;
  }
  return peerHost();
}

} // namespace

StaticNodeRegistry MeshGroupRegistryBuilder::buildFromSettings()
{
  migrateLegacyPeerFromClientSettings();
  const auto local = Settings::value(Settings::Core::ComputerName).toString().trimmed();
  const auto host = peerHost();
  const auto screen = peerScreen();

  QVector<MeshPeerEndpoint> peers;
  if (!host.isEmpty()) {
    MeshPeerEndpoint endpoint;
    endpoint.screenName = screen;
    endpoint.host = host;
    endpoint.port = kDefaultDeskflowPort;
    peers.append(endpoint);
  }

  return StaticNodeRegistry(local, peers);
}

} // namespace deskflow::mesh