/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "usecases/SymmetricMeshUseCase.h"

#include "usecases/MeshPeerRediscoveryUseCase.h"
#include "usecases/MeshPeerRediscoveryPolicy.h"
#include "common/Settings.h"
#include "config/ServerConfig.h"
#include "usecases/LayoutSyncUseCase.h"
#include "core/CoreProcess.h"
#include "ports/IMeshOutboundLauncher.h"
#include "ports/IMeshOutboundSettingsWriter.h"
#include "ports/IPeerReachabilityPort.h"
#include "ports/ITopologyPort.h"
#include "common/adapters/SettingsLayoutStore.h"
#include "common/adapters/QtLocalAddressProbe.h"
#include "common/adapters/SettingsPeerEndpointStore.h"
#include "deskflow/MeshRuntimeAccess.h"
#include "deskflow/mesh/IMeshRuntimeQuery.h" // isMeshGroupConfigured via meshRuntimeQuery()
#include "net/FingerprintDatabase.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSettings>
#include <QStandardPaths>

#include <atomic>

namespace deskflow::gui::usecases {

namespace {


QString s_lastOutboundSettingsPath;
QString s_lastOutboundPeerHost;
std::atomic<bool> s_outboundProbeActive{false};

void launchOutboundProcess(deskflow::gui::ports::IMeshOutboundLauncher &outbound, const QString &path, const QString &host)
{
  s_lastOutboundSettingsPath = path;
  s_lastOutboundPeerHost = host;
  if (outbound.isRunning()) {
    outbound.stop();
  }
  outbound.start(path);
}

QString outboundDialHostFromPlan(const deskflow::mesh::MeshRuntimePlan &plan, const QString &lastPeerHost)
{
  if (!plan.outboundLinks.isEmpty()) {
    return plan.outboundLinks.first().peer.host;
  }
  if (!lastPeerHost.isEmpty() && !deskflow::common::adapters::QtLocalAddressProbe{}.isLocalHost(lastPeerHost)) {
    qInfo("mesh outbound: registry empty, dialing lastPeerHost %s", qPrintable(lastPeerHost));
    return lastPeerHost;
  }
  return {};
}

QString peerScreenFromSettings()
{
  const auto registry = deskflow::mesh::meshRuntimeQuery().loadRegistry();
  if (!registry.groupPeers().isEmpty()) {
    return registry.groupPeers().first().screenName;
  }
  return {};
}

} // namespace

bool SymmetricMeshUseCase::isEnabled()
{
  return deskflow::mesh::meshRuntimeQuery().isMeshGroupConfigured();
}

deskflow::mesh::MeshRuntimePlan SymmetricMeshUseCase::currentPlan()
{
  return deskflow::mesh::meshRuntimeQuery().runtimePlan();
}

void SymmetricMeshUseCase::applyPrimaryServerMode(deskflow::gui::CoreProcess &coreProcess)
{
  if (!isEnabled()) {
    return;
  }

  Settings::setValue(Settings::Core::CoreMode, Settings::CoreMode::Server);
  coreProcess.setMode(Settings::CoreMode::Server);
}

void SymmetricMeshUseCase::prepareSymmetricStart(deskflow::gui::CoreProcess &coreProcess, ServerConfig &serverConfig)
{
  if (!isEnabled()) {
    return;
  }

  applyPrimaryServerMode(coreProcess);
  const bool discoverPeer =
      Settings::value(Settings::Security::TlsEnabled).toBool() &&
      Settings::value(Settings::Security::CheckPeers).toBool();
  Settings::setValue(Settings::Client::AutoServerDiscovery, discoverPeer);

  const auto peerScreen = peerScreenFromSettings();
  const bool hasAuthorityLayout = deskflow::common::adapters::SettingsLayoutStore().currentLayout().has_value();
  if (!hasAuthorityLayout &&
      deskflow::gui::ports::topologyPort().ensurePeerInServerGrid(serverConfig, peerScreen)) {
    serverConfig.commit();
    Settings::save();
    qInfo("mesh layout: added peer %s to server grid", qPrintable(peerScreen));
  }

  if (LayoutSyncUseCase::reloadAuthorityLayoutFromSettings(serverConfig)) {
    serverConfig.commit();
    Settings::save();
    qInfo("mesh layout: applied authority layout from settings");
  } else if (LayoutSyncUseCase::syncLocalExtendedDisplaysToGrid(serverConfig)) {
    serverConfig.commit();
    Settings::save();
    qInfo("mesh layout: synced local extended displays into aliases");
  }
}

QString SymmetricMeshUseCase::writeOutboundClientSettings(const QString &peerHost)
{
  return deskflow::gui::ports::meshOutboundSettingsWriter().writeClientSettings(peerHost);
}

void SymmetricMeshUseCase::startOutboundIfNeeded(deskflow::gui::CoreProcess &primaryCore,
                                                deskflow::gui::ports::IMeshOutboundLauncher &outbound,
                                                MeshPeerRediscoveryUseCase *peerRediscovery)
{
  if (!isEnabled()) {
    stopOutbound(outbound);
    return;
  }

  if (primaryCore.mode() != Settings::CoreMode::Server || !primaryCore.isStarted() ||
      !primaryCore.isDesktopCoreProcessAlive()) {
    return;
  }

  const auto lastPeerHost = deskflow::common::adapters::peerEndpointStore().snapshot().effectivePeerHost();
  if (lastPeerHost.isEmpty()) {
    if (peerRediscovery != nullptr) {
      peerRediscovery->requestRefresh();
    }
    return;
  }

  const auto plan = currentPlan();
  const QString host = outboundDialHostFromPlan(plan, lastPeerHost);
  if (!plan.listenOnDefaultPort || host.isEmpty()) {
    qInfo(
        "mesh outbound: not starting (listen=%d outboundLinks=%d lastPeerHost=%s)",
        plan.listenOnDefaultPort ? 1 : 0, static_cast<int>(plan.outboundLinks.size()),
        lastPeerHost.isEmpty() ? "empty" : "set");
    return;
  }

  const auto path = writeOutboundClientSettings(host);
  // Keep a running outbound client when peer/host unchanged — do not SIGTERM-restart
  // just because the handshake has not reported connected yet (avoids exit-15 storms / UI "未启动").
  if (outbound.isRunning() && outbound.isPeerConnected() && s_lastOutboundSettingsPath.isEmpty()) {
    s_lastOutboundSettingsPath = path;
    s_lastOutboundPeerHost = host;
  }
  if (outbound.isRunning() && path == s_lastOutboundSettingsPath && host == s_lastOutboundPeerHost) {
    return;
  }

  if (deskflow::common::adapters::QtLocalAddressProbe{}.isLocalHost(host)) {
    launchOutboundProcess(outbound, path, host);
    return;
  }

  if (s_outboundProbeActive.exchange(true)) {
    qDebug("mesh outbound: reachability probe already in flight");
    return;
  }

  const auto &reachability = deskflow::gui::ports::peerReachabilityPort();
  const auto probeOpts = reachability.meshOutboundProbeOptions(host);
  const quint16 peerPort = probeOpts.port;
  qInfo(
      "mesh outbound: probing peer %s:%u (optional ping=%d)", qPrintable(host), peerPort,
      probeOpts.tryPing ? 1 : 0
  );

  QObject *context = QCoreApplication::instance();
  reachability.probeAsync(
      probeOpts, context,
      [peerRediscovery, &outbound, path, host, peerPort](
          const deskflow::common::adapters::PeerReachabilityResult &result) {
        s_outboundProbeActive = false;
        if (!result.tcpOk) {
          qWarning(
              "mesh outbound: peer %s:%u tcp unreachable (ping tried=%d ok=%d), running ROAM discovery",
              qPrintable(host), peerPort, result.pingAttempted ? 1 : 0, result.pingOk ? 1 : 0
          );
          if (peerRediscovery != nullptr) {
            peerRediscovery->notifyPeerReachabilityFailed();
            QMetaObject::invokeMethod(peerRediscovery, &MeshPeerRediscoveryUseCase::requestRefresh,
                                      Qt::QueuedConnection);
          }
          if (!deskflow::gui::usecases::shouldLaunchOutboundToPeer(result.tcpOk)) {
            return;
          }
        } else if (!result.reachable) {
          qWarning(
              "mesh outbound: reachability probe partial failure on %s, dialing anyway", qPrintable(host)
          );
        }
        launchOutboundProcess(outbound, path, host);
      }
  );
}

void SymmetricMeshUseCase::stopOutbound(deskflow::gui::ports::IMeshOutboundLauncher &outbound)
{
  outbound.stop();
}

void SymmetricMeshUseCase::invalidateOutboundLaunchCache()
{
  s_lastOutboundSettingsPath.clear();
  s_lastOutboundPeerHost.clear();
}

void SymmetricMeshUseCase::ensureOutboundRunning(CoreProcess &primaryCore,
                                                 deskflow::gui::ports::IMeshOutboundLauncher &outbound,
                                                 MeshPeerRediscoveryUseCase *peerRediscovery)
{
  if (!isEnabled() || primaryCore.mode() != Settings::CoreMode::Server || !primaryCore.isStarted() ||
      !primaryCore.isDesktopCoreProcessAlive()) {
    return;
  }
  const auto lastPeerHost = deskflow::common::adapters::peerEndpointStore().snapshot().effectivePeerHost();
  const auto plan = currentPlan();
  if (!plan.listenOnDefaultPort || outboundDialHostFromPlan(plan, lastPeerHost).isEmpty()) {
    return;
  }
  if (outbound.isRunning()) {
    return;
  }
  invalidateOutboundLaunchCache();
  qInfo("mesh outbound: ensure running (core state=%d)", static_cast<int>(primaryCore.processState()));
  startOutboundIfNeeded(primaryCore, outbound, peerRediscovery);
}

bool SymmetricMeshUseCase::tryAutoTrustMeshPeerFingerprint(const Fingerprint &peer, const QString &trustedDbPath)
{
  if (!isEnabled() || trustedDbPath.isEmpty() || !peer.isValid()) {
    return false;
  }
  if (Settings::value(Settings::Pairing::GroupKey).toString().trimmed().isEmpty()) {
    return false;
  }
  if (!Settings::value(Settings::Security::TlsEnabled).toBool() ||
      !Settings::value(Settings::Security::CheckPeers).toBool()) {
    return false;
  }

  FingerprintDatabase db;
  db.read(trustedDbPath);
  if (db.isTrusted(peer)) {
    return true;
  }

  db.addTrusted(peer);
  if (!db.write(trustedDbPath)) {
    qWarning("mesh TLS: unable to write peer fingerprint to %s", qPrintable(trustedDbPath));
    return false;
  }

  if (trustedDbPath == Settings::tlsTrustedClientsDb()) {
    deskflow::gui::ports::meshOutboundSettingsWriter().syncTlsMaterialToOutboundSession();
  }
  qInfo("mesh TLS: auto-trusted peer fingerprint (group key)");
  return true;
}

} // namespace deskflow::gui::usecases