/*
 * Deskflow-Pro
 */

#include "usecases/MeshPeerRediscoveryUseCase.h"

#include "common/Settings.h"
#include "common/adapters/QtLocalAddressProbe.h"
#include "deskflow/ServerDiscovery.h"
#include "deskflow/mesh/MeshGroupRegistryBuilder.h"
#include "deskflow/MeshRuntimeAccess.h"

namespace deskflow::gui::usecases {

namespace {

bool discoveryAllowed()
{
  return Settings::value(Settings::Security::TlsEnabled).toBool() &&
         Settings::value(Settings::Security::CheckPeers).toBool();
}

QString expectedPeerScreenName()
{
  const auto fromSettings = Settings::value(Settings::Pairing::LastPeerScreenName).toString().trimmed();
  if (!fromSettings.isEmpty()) {
    return fromSettings;
  }
  const auto registry = deskflow::mesh::MeshRuntimeAccess::loadRegistry();
  if (!registry.groupPeers().isEmpty()) {
    return registry.groupPeers().first().screenName.trimmed();
  }
  return {};
}

} // namespace

QString MeshPeerRediscoveryUseCase::probePeerHostViaDiscovery()
{
  if (!discoveryAllowed()) {
    return {};
  }
  const auto localName = Settings::value(Settings::Core::ComputerName).toString().trimmed();
  if (localName.isEmpty()) {
    return {};
  }
  const auto result = deskflow::discovery::findServer(localName, 1200);
  if (result.status != deskflow::discovery::Result::Status::Found) {
    return {};
  }
  const QString host = result.address.toString();
  static const deskflow::common::adapters::QtLocalAddressProbe kLocalProbe;
  if (kLocalProbe.isLocalHost(host)) {
    return {};
  }
  return host;
}

bool MeshPeerRediscoveryUseCase::refreshPeerHostFromDiscovery()
{
  const QString host = probePeerHostViaDiscovery();
  if (host.isEmpty()) {
    return false;
  }
  const QString screen = expectedPeerScreenName();
  if (screen.isEmpty()) {
    return false;
  }
  return applyPeerEndpoint(screen, host, static_cast<quint16>(Settings::value(Settings::Core::Port).toUInt()));
}

bool MeshPeerRediscoveryUseCase::isExpectedPeerScreen(const QString &screenName)
{
  const auto expected = expectedPeerScreenName();
  if (expected.isEmpty()) {
    return !screenName.trimmed().isEmpty();
  }
  return expected.compare(screenName.trimmed(), Qt::CaseInsensitive) == 0;
}

bool MeshPeerRediscoveryUseCase::applyPeerEndpoint(const QString &screenName, const QString &host, const quint16 port)
{
  (void)port;
  const QString trimmedHost = host.trimmed();
  static const deskflow::common::adapters::QtLocalAddressProbe kLocalProbe;
  if (trimmedHost.isEmpty() || deskflow::mesh::MeshGroupRegistryBuilder::isLocalPeerHost(trimmedHost, kLocalProbe) ||
      !isExpectedPeerScreen(screenName)) {
    return false;
  }
  const QString localName = Settings::value(Settings::Core::ComputerName).toString().trimmed();
  if (screenName.compare(localName, Qt::CaseInsensitive) == 0) {
    return false;
  }
  const QString prior = Settings::value(Settings::Pairing::LastPeerHost).toString().trimmed();
  if (prior == trimmedHost) {
    return false;
  }
  Settings::setValue(Settings::Pairing::LastPeerHost, trimmedHost);
  Settings::setValue(Settings::Client::RemoteHost, trimmedHost);
  QStringList recent = Settings::value(Settings::Client::RecentRemoteHosts).toStringList();
  recent.removeAll(trimmedHost);
  recent.prepend(trimmedHost);
  while (recent.size() > 8) {
    recent.removeLast();
  }
  Settings::setValue(Settings::Client::RecentRemoteHosts, recent);
  Settings::save(false);
  qInfo("mesh peer endpoint updated: %s @ %s (was %s)", qPrintable(screenName), qPrintable(trimmedHost),
        qPrintable(prior.isEmpty() ? QStringLiteral("—") : prior));
  return true;
}

} // namespace deskflow::gui::usecases