/*
 * Deskflow-Pro
 */

#include "usecases/MeshPeerRediscoveryUseCase.h"

#include "usecases/MeshPeerRediscoveryPolicy.h"
#include "common/Settings.h"
#include "common/adapters/PeerEndpointAccess.h"
#include "common/adapters/SettingsPeerEndpointStore.h"
#include "common/adapters/MeshPeerDiscoveryDnsResolve.h"
#include "common/adapters/QtLocalAddressProbe.h"
#include "deskflow/discovery/IDiscoveryTransport.h"
#include "deskflow/MeshRuntimeAccess.h"
#include "deskflow/mesh/IMeshRuntimeQuery.h"
#include "deskflow/pairing/PeerEndpointService.h"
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
  const auto fromSettings = deskflow::common::adapters::peerEndpointStore().snapshot().lastPeerScreenName;
  if (!fromSettings.isEmpty()) {
    return fromSettings;
  }
  const auto registry = deskflow::mesh::meshRuntimeQuery().loadRegistry();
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

  const auto &discovery = deskflow::discovery::defaultDiscoveryClientTransport();
  deskflow::discovery::Result result{deskflow::discovery::Result::Status::NotFound, {}, 0};
  if (preferBroadcastBeforeDirectedHints(stalePeerReachability)) {
    result = discovery.locateServer(localName, kBroadcastDiscoveryMs);
    if (result.status != deskflow::discovery::Result::Status::Found && !hints.isEmpty()) {
      deskflow::discovery::DiscoveryLocateOptions directed;
      directed.clientScreenName = localName;
      directed.timeoutMs = kDirectedDiscoveryMs;
      directed.directedHints = hints;
      result = discovery.locateServer(directed);
    }
  } else if (!hints.isEmpty()) {
    deskflow::discovery::DiscoveryLocateOptions directed;
    directed.clientScreenName = localName;
    directed.timeoutMs = kBroadcastDiscoveryMs;
    directed.directedHints = hints;
    result = discovery.locateServer(directed);
    if (result.status != deskflow::discovery::Result::Status::Found) {
      result = discovery.locateServer(localName, kBroadcastDiscoveryMs);
    }
  } else {
    result = discovery.locateServer(localName, kBroadcastDiscoveryMs);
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
  return deskflow::common::adapters::peerEndpointService().applyPeerEndpoint(
      screenName, host, port, [](const QString &name) { return isExpectedPeerScreen(name); }
  );
}

} // namespace deskflow::gui::usecases