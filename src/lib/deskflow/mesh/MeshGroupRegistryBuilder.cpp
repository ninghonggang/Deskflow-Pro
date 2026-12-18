/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/mesh/MeshGroupRegistryBuilder.h"

#include "common/Settings.h"
#include "deskflow/pairing/PairingGroupKey.h"

#include <QHostAddress>
#include <QNetworkInterface>

namespace deskflow::mesh {

namespace {

bool isLoopbackOrLocalAddress(const QString &host) // NOLINT(misc-use-internal-linkage)
{
  const QString trimmed = host.trimmed();
  if (trimmed.isEmpty()) {
    return true;
  }
  const QString lower = trimmed.toLower();
  if (lower == QLatin1String("localhost") || lower.startsWith(QLatin1String("127."))) {
    return true;
  }
  const QHostAddress addr(trimmed);
  if (!addr.isNull() && addr.isLoopback()) {
    return true;
  }
  if (!addr.isNull()) {
    for (const auto &local : QNetworkInterface::allAddresses()) {
      if (local == addr) {
        return true;
      }
    }
  }
  return false;
}

void sanitizeLastPeerHostFromRecents()
{
  const auto current = Settings::value(Settings::Pairing::LastPeerHost).toString().trimmed();
  if (!current.isEmpty() && !isLoopbackOrLocalAddress(current)) {
    return;
  }
  for (const auto &candidate : Settings::value(Settings::Client::RecentRemoteHosts).toStringList()) {
    const auto host = candidate.trimmed();
    if (host.isEmpty() || isLoopbackOrLocalAddress(host)) {
      continue;
    }
    Settings::setValue(Settings::Pairing::LastPeerHost, host);
    Settings::setValue(Settings::Client::RemoteHost, host);
    qInfo("mesh pairing: corrected lastPeerHost to %s", qPrintable(host));
    return;
  }
}

void migrateLegacyPeerFromClientSettings()
{
  sanitizeLastPeerHostFromRecents();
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
  return Settings::value(Settings::Pairing::LastPeerScreenName).toString().trimmed();
}

} // namespace

bool MeshGroupRegistryBuilder::isLocalPeerHost(const QString &host)
{
  return isLoopbackOrLocalAddress(host);
}

StaticNodeRegistry MeshGroupRegistryBuilder::buildFromSettings()
{
  migrateLegacyPeerFromClientSettings();
  const auto local = Settings::value(Settings::Core::ComputerName).toString().trimmed();
  const auto host = peerHost();
  const auto screen = peerScreen();

  QVector<MeshPeerEndpoint> peers;
  if (!host.isEmpty() && !isLoopbackOrLocalAddress(host) && !screen.isEmpty()) {
    MeshPeerEndpoint endpoint;
    endpoint.screenName = screen;
    endpoint.host = host;
    endpoint.port = kDefaultDeskflowPort;
    peers.append(endpoint);
  }

  return StaticNodeRegistry(local, peers);
}

} // namespace deskflow::mesh