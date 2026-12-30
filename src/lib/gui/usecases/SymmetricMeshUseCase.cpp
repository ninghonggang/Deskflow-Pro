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
#include "ports/ITopologyPort.h"
#include "common/adapters/SettingsLayoutStore.h"
#include "common/adapters/PeerReachabilityProbe.h"
#include "common/adapters/QtLocalAddressProbe.h"
#include "common/adapters/SettingsPeerEndpointStore.h"
#include "deskflow/MeshRuntimeAccess.h"
#include "deskflow/mesh/IMeshRuntimeQuery.h"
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

deskflow::common::adapters::PeerReachabilityOptions meshProbeOptions(const QString &host)
{
  deskflow::common::adapters::PeerReachabilityOptions opts;
  opts.host = host;
  const auto port = Settings::value(Settings::Core::Port).toUInt();
  opts.port = port > 0 ? static_cast<quint16>(port) : 24800;
  opts.tryPing = Settings::value(Settings::Pairing::MeshProbeUsePing).toBool();
  opts.usePlainTcpProbe = false;
  return opts;
}

void launchOutboundProcess(deskflow::gui::ports::IMeshOutboundLauncher &outbound, const QString &path, const QString &host)
{
  s_lastOutboundSettingsPath = path;
  s_lastOutboundPeerHost = host;
  if (outbound.isRunning()) {
    outbound.stop();
  }
  outbound.start(path);
}

QString meshOutboundSettingsPath()
{
#if defined(Q_OS_WIN)
  // AppConfigLocation contains spaces ("Deskflow Pro"); script/argv launches truncate -s on Windows.
  return QDir::homePath() + QStringLiteral("/mesh-outbound-client.ini");
#else
  const auto dir = QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
  QDir().mkpath(dir);
  return dir + QStringLiteral("/mesh-outbound-client.ini");
#endif
}

QString meshOutboundTlsDirForSettings(const QString &outboundSettingsPath)
{
  const auto meshTlsDir = QFileInfo(outboundSettingsPath).absolutePath() + QStringLiteral("/tls");
  QDir().mkpath(meshTlsDir);
  return meshTlsDir;
}

QString syncMeshOutboundTlsFiles(const QString &outboundSettingsPath, const QString &certificateSourcePath)
{
  const auto meshTlsDir = meshOutboundTlsDirForSettings(outboundSettingsPath);

  const auto copyIfSourceExists = [&](const QString &sourcePath) {
    if (sourcePath.isEmpty() || !QFile::exists(sourcePath)) {
      return;
    }
    const auto destPath = meshTlsDir + QLatin1Char('/') + QFileInfo(sourcePath).fileName();
    QFile::remove(destPath);
    QFile::copy(sourcePath, destPath);
  };

  copyIfSourceExists(Settings::tlsTrustedServersDb());
  copyIfSourceExists(Settings::tlsTrustedClientsDb());

  QString certPath = certificateSourcePath;
  if (certPath.isEmpty()) {
    certPath = Settings::value(Settings::Security::Certificate).toString();
  }
  if (!certPath.isEmpty() && QFile::exists(certPath)) {
    const QString leaf = QFileInfo(certPath).fileName();
    const QString destCert = meshTlsDir + QLatin1Char('/') + leaf;
    QFile::remove(destCert);
    QFile::copy(certPath, destCert);
    return destCert;
  }
  return certPath;
}

void copySecurityAndIdentity(QSettings &dest, const QSettings &src)
{
  const QStringList keys = src.allKeys();
  for (const auto &key : keys) {
    if (key.startsWith(QStringLiteral("security/")) || key.startsWith(QStringLiteral("core/computerName")) ||
        key.startsWith(QStringLiteral("core/useHooks")) || key.startsWith(QStringLiteral("core/display")) ||
        (key.startsWith(QStringLiteral("client/")) && key != QStringLiteral("client/autoServerDiscovery")) ||
        key.startsWith(QStringLiteral("pairing/"))) {
      dest.setValue(key, src.value(key));
    }
  }
}

QString resolveOutboundCertificatePath()
{
  QString certPath = Settings::value(Settings::Security::Certificate).toString();
  const QString proSibling =
      QFileInfo(certPath).absolutePath() + QStringLiteral("/deskflow-pro.pem");
  if ((certPath.endsWith(QStringLiteral("/deskflow.pem")) || certPath.endsWith(QStringLiteral("\\deskflow.pem"))) &&
      QFile::exists(proSibling)) {
    certPath = proSibling;
  }
  return certPath;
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
  return deskflow::mesh::MeshRuntimeAccess::isMeshGroupConfigured();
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
  const auto path = meshOutboundSettingsPath();
  const QSettings mainSettings(Settings::settingsFile(), QSettings::IniFormat);

  QSettings outbound(path, QSettings::IniFormat);
  outbound.clear();
  copySecurityAndIdentity(outbound, mainSettings);
  const QString certSource = resolveOutboundCertificatePath();
  outbound.setValue(Settings::Core::MeshOutboundSession, true);
  outbound.setValue(Settings::Pairing::SymmetricMeshEnabled, true);

  outbound.setValue(Settings::Core::CoreMode, static_cast<int>(Settings::CoreMode::Client));
  outbound.setValue(Settings::Client::RemoteHost, peerHost);
  // Mesh-outbound dials an explicit peer host; UDP discovery here delays TLS and
  // interacts badly with GUI rediscovery restarts (R1-4 stability).
  outbound.setValue(Settings::Client::AutoServerDiscovery, false);
#if defined(Q_OS_WIN)
  // Win: merged QProcess stdout is often empty; core log file is the ops source of truth.
  outbound.setValue(Settings::Log::ToFile, true);
  outbound.setValue(Settings::Log::File, QDir::home().filePath(QStringLiteral("mesh-outbound-core.log")));
  outbound.setValue(Settings::Log::Level, QStringLiteral("Info"));
#else
  // Mac: parse hello lines from QProcess for MeshOutboundProcess.
  outbound.setValue(Settings::Log::ToFile, false);
#endif
  const QString certPath = syncMeshOutboundTlsFiles(path, certSource);
  outbound.setValue(Settings::Security::Certificate, certPath);
  outbound.sync();

#if defined(Q_OS_WIN)
  // Older GUI builds launched mesh-outbound from LocalAppData (spaces in path). Keep a mirror until
  // every node runs the homePath()-based launcher.
  const QString legacyGuiDir =
      QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
  if (!legacyGuiDir.isEmpty() && legacyGuiDir != QFileInfo(path).absolutePath()) {
    QDir().mkpath(legacyGuiDir);
    const auto legacyIni = legacyGuiDir + QStringLiteral("/mesh-outbound-client.ini");
    QFile::remove(legacyIni);
    QFile::copy(path, legacyIni);
    const QString legacyCert = syncMeshOutboundTlsFiles(legacyIni, certSource);
    QSettings legacySettings(legacyIni, QSettings::IniFormat);
    legacySettings.setValue(Settings::Security::Certificate, legacyCert);
    legacySettings.sync();
  }
#endif

  return path;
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

  const auto probeOpts = meshProbeOptions(host);
  const quint16 peerPort = probeOpts.port;
  qInfo(
      "mesh outbound: probing peer %s:%u (optional ping=%d)", qPrintable(host), peerPort,
      probeOpts.tryPing ? 1 : 0
  );

  QObject *context = QCoreApplication::instance();
  deskflow::common::adapters::PeerReachabilityProbe::probeAsync(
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
    syncMeshOutboundTlsFiles(meshOutboundSettingsPath(), resolveOutboundCertificatePath());
  }
  qInfo("mesh TLS: auto-trusted peer fingerprint (group key)");
  return true;
}

} // namespace deskflow::gui::usecases