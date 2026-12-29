/*
 * Deskflow-Pro
 */

#include "usecases/MeshPeerRediscoveryUseCase.h"

#include "usecases/MeshPeerRediscoveryPolicy.h"
#include "common/Settings.h"
#include "common/adapters/MeshPeerDiscoveryDnsResolve.h"
#include "common/adapters/QtLocalAddressProbe.h"
#include "deskflow/ServerDiscovery.h"
#include "deskflow/mesh/MeshGroupRegistryBuilder.h"
#include "deskflow/MeshRuntimeAccess.h"
#include "usecases/MeshPeerDiscoveryHints.h"

#include <QMetaObject>
#include <QPointer>
#include <QSet>
#include <QTimer>
#include <QtConcurrent>

namespace deskflow::gui::usecases {

namespace {

constexpr int kBroadcastDiscoveryMs = 2500;
constexpr int kDirectedDiscoveryMs = 1500;

bool discoveryAllowed()
{
  return Settings::value(Settings::Security::TlsEnabled).toBool() &&
         Settings::value(Settings::Security::CheckPeers).toBool();
}

QStringList collectConfiguredHostTokens()
{
  QStringList tokens;
  tokens.append(splitHostHintTokens(Settings::value(Settings::Pairing::LastPeerHost).toString()));
  tokens.append(splitHostHintTokens(Settings::value(Settings::Client::RemoteHost).toString()));
  for (const QString &recent : Settings::value(Settings::Client::RecentRemoteHosts).toStringList()) {
    tokens.append(splitHostHintTokens(recent));
  }
  return tokens;
}

QList<QHostAddress> discoveryHintsOnWorker(const QStringList &hostTokens)
{
  QSet<QHostAddress> uniq;
  for (const QHostAddress &addr : literalIpv4HintsFromHostTokens(hostTokens)) {
    uniq.insert(addr);
  }
  for (const QHostAddress &addr :
       deskflow::common::adapters::resolveIpv4ForHostnames(hostnamesNeedingDnsFromHostTokens(hostTokens))) {
    uniq.insert(addr);
  }
  return uniq.values();
}

QString expectedPeerScreenName()
{
  const auto fromSettings = Settings::value(Settings::Pairing::LastPeerScreenName).toString().trimmed();
  if (!fromSettings.isEmpty()) {
    return fromSettings;
  }
  const auto registry = deskflow::mesh::MeshRuntimeAccess::loadRegistry();
  if (!registry.groupPeers().empty()) {
    return registry.groupPeers().first().screenName.trimmed();
  }
  return {};
}

} // namespace

MeshPeerRediscoveryUseCase::MeshPeerRediscoveryUseCase(QObject *parent) : QObject(parent)
{
}

QString MeshPeerRediscoveryUseCase::probePeerHostViaDiscoveryOnWorker(bool stalePeerReachability)
{
  if (!discoveryAllowed()) {
    return {};
  }
  const auto localName = Settings::value(Settings::Core::ComputerName).toString().trimmed();
  if (localName.isEmpty()) {
    return {};
  }
  const auto hostTokens = collectConfiguredHostTokens();
  const auto hints = discoveryHintsOnWorker(hostTokens);

  deskflow::discovery::Result result{deskflow::discovery::Result::Status::NotFound, {}, 0};
  if (preferBroadcastBeforeDirectedHints(stalePeerReachability)) {
    result = deskflow::discovery::findServer(localName, kBroadcastDiscoveryMs);
    if (result.status != deskflow::discovery::Result::Status::Found && !hints.isEmpty()) {
      result = deskflow::discovery::findServer(
          localName, kDirectedDiscoveryMs, deskflow::discovery::kDiscoveryPort, hints
      );
    }
  } else if (!hints.isEmpty()) {
    result = deskflow::discovery::findServer(
        localName, kBroadcastDiscoveryMs, deskflow::discovery::kDiscoveryPort, hints
    );
    if (result.status != deskflow::discovery::Result::Status::Found) {
      result = deskflow::discovery::findServer(localName, kBroadcastDiscoveryMs);
    }
  } else {
    result = deskflow::discovery::findServer(localName, kBroadcastDiscoveryMs);
  }
  if (result.status != deskflow::discovery::Result::Status::Found) {
    return {};
  }
  const QString host = result.address.toString();
  qInfo("mesh ROAM: discovery found peer server at %s", qPrintable(host));
  static const deskflow::common::adapters::QtLocalAddressProbe kLocalProbe;
  if (kLocalProbe.isLocalHost(host)) {
    return {};
  }
  return host;
}

void MeshPeerRediscoveryUseCase::notifyPeerReachabilityFailed()
{
  m_stalePeerReachability.store(true);
}

void MeshPeerRediscoveryUseCase::clearStalePeerReachability()
{
  m_stalePeerReachability.store(false);
}

void MeshPeerRediscoveryUseCase::requestRefresh()
{
  if (!discoveryAllowed()) {
    Q_EMIT refreshFinished(false);
    return;
  }

  bool expected = false;
  if (!m_probeInFlight.compare_exchange_strong(expected, true)) {
    return;
  }

  QPointer<MeshPeerRediscoveryUseCase> self(this);
  const bool staleReach = m_stalePeerReachability.load();
  (void)QtConcurrent::run([self, staleReach]() {
    const QString host = self ? probePeerHostViaDiscoveryOnWorker(staleReach) : QString{};
    if (!self) {
      return;
    }
    QTimer::singleShot(0, self, [self, host]() {
      if (!self) {
        return;
      }
      bool changed = false;
      if (!host.isEmpty()) {
        changed = refreshPeerHostFromDiscoveryOnMain(host);
      }
      if (changed) {
        self->m_stalePeerReachability.store(false);
      }
      self->finishRefresh(changed);
    });
  });
}

void MeshPeerRediscoveryUseCase::finishRefresh(bool settingsChanged)
{
  m_probeInFlight.store(false);
  Q_EMIT refreshFinished(settingsChanged);
}

bool MeshPeerRediscoveryUseCase::refreshPeerHostFromDiscoveryOnMain(const QString &host)
{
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
  const QString trimmedScreen = screenName.trimmed();
  const QString priorScreen = Settings::value(Settings::Pairing::LastPeerScreenName).toString().trimmed();
  bool pairingUpdated = false;
  if (!trimmedScreen.isEmpty() && trimmedScreen.compare(localName, Qt::CaseInsensitive) != 0 &&
      (priorScreen.isEmpty() || priorScreen.compare(trimmedScreen, Qt::CaseInsensitive) != 0)) {
    Settings::setValue(Settings::Pairing::LastPeerScreenName, trimmedScreen);
    pairingUpdated = true;
  }

  const QString prior = Settings::value(Settings::Pairing::LastPeerHost).toString().trimmed();
  if (prior == trimmedHost) {
    if (pairingUpdated) {
      Settings::save(false);
      qInfo("mesh peer screen name updated: %s @ %s", qPrintable(trimmedScreen), qPrintable(trimmedHost));
      return true;
    }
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