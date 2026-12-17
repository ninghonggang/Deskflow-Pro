/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "usecases/SymmetricMeshUseCase.h"

#include "common/Settings.h"
#include "config/ServerConfig.h"
#include "core/CoreProcess.h"
#include "core/MeshOutboundProcess.h"
#include "usecases/MeshLayoutUseCase.h"
#include "deskflow/mesh/LocalInputRouter.h"
#include "deskflow/mesh/MeshOrchestrator.h"
#include "deskflow/mesh/StaticNodeRegistry.h"
#include "deskflow/mesh/SymmetricListenAndDialStrategy.h"
#include "deskflow/pairing/PairingGroupKey.h"

#include <QDir>
#include <QSettings>
#include <QStandardPaths>

namespace deskflow::gui::usecases {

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

QString peerHostFromSettings()
{
  const auto paired = Settings::value(Settings::Pairing::LastPeerHost).toString().trimmed();
  if (!paired.isEmpty()) {
    return paired;
  }
  return Settings::value(Settings::Client::RemoteHost).toString().trimmed();
}

QString localScreenFromSettings()
{
  return Settings::value(Settings::Core::ComputerName).toString();
}

QString peerScreenFromSettings()
{
  const auto paired = Settings::value(Settings::Pairing::LastPeerScreenName).toString().trimmed();
  if (!paired.isEmpty()) {
    return paired;
  }
  return QString();
}

void copySecurityAndIdentity(QSettings &dest, const QSettings &src)
{
  const QStringList keys = src.allKeys();
  for (const auto &key : keys) {
    if (key.startsWith(QStringLiteral("security/")) || key.startsWith(QStringLiteral("core/computerName")) ||
        key.startsWith(QStringLiteral("core/useHooks")) || key.startsWith(QStringLiteral("core/display")) ||
        key.startsWith(QStringLiteral("client/")) || key.startsWith(QStringLiteral("server/enableClipboard")) ||
        key.startsWith(QStringLiteral("pairing/groupKey"))) {
      dest.setValue(key, src.value(key));
    }
  }
}

QString meshOutboundSettingsPath()
{
  const auto dir = QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
  QDir().mkpath(dir);
  return dir + QStringLiteral("/mesh-outbound-client.ini");
}

} // namespace

bool SymmetricMeshUseCase::isEnabled()
{
  const auto meshFlag = Settings::value(Settings::Pairing::SymmetricMeshEnabled);
  if (meshFlag.isValid() && !meshFlag.toBool()) {
    return false;
  }

  migrateLegacyPeerFromClientSettings();

  const bool pairedGroup = deskflow::pairing::hasConfiguredGroupKey();
  if (pairedGroup && (!Settings::value(Settings::Pairing::SymmetricMeshEnabled).isValid())) {
    Settings::setValue(Settings::Pairing::SymmetricMeshEnabled, true);
  }

  return pairedGroup || !peerHostFromSettings().isEmpty();
}

deskflow::mesh::MeshRuntimePlan SymmetricMeshUseCase::currentPlan()
{
  if (!isEnabled()) {
    return {};
  }

  const auto peerHost = peerHostFromSettings();
  const auto peerScreen = peerScreenFromSettings().isEmpty() ? peerHost : peerScreenFromSettings();

  deskflow::mesh::StaticNodeRegistry registry(
      localScreenFromSettings(),
      {deskflow::mesh::MeshPeerEndpoint{peerScreen, peerHost, deskflow::mesh::kDefaultDeskflowPort}}
  );
  deskflow::mesh::SymmetricListenAndDialStrategy strategy;
  deskflow::mesh::LocalInputRouter router(localScreenFromSettings());
  deskflow::mesh::MeshOrchestrator orchestrator(strategy, registry, router);
  return orchestrator.runtimePlan();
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
  // Primary core listens; outbound client dials the peer (symmetric mesh).
  Settings::setValue(Settings::Client::AutoServerDiscovery, false);

  const auto peerScreen = peerScreenFromSettings();
  if (MeshLayoutUseCase::ensurePeerInGrid(serverConfig, peerScreen)) {
    serverConfig.commit();
    Settings::save();
    qInfo("mesh layout: added peer %s to server grid", qPrintable(peerScreen));
  }
}

QString SymmetricMeshUseCase::writeOutboundClientSettings(const QString &peerHost)
{
  const auto path = meshOutboundSettingsPath();
  const QSettings mainSettings(Settings::settingsFile(), QSettings::IniFormat);

  QSettings outbound(path, QSettings::IniFormat);
  outbound.clear();
  copySecurityAndIdentity(outbound, mainSettings);

  outbound.setValue(Settings::Core::CoreMode, static_cast<int>(Settings::CoreMode::Client));
  outbound.setValue(Settings::Client::RemoteHost, peerHost);
  outbound.setValue(Settings::Client::AutoServerDiscovery, false);
  outbound.sync();

  return path;
}

void SymmetricMeshUseCase::startOutboundIfNeeded(deskflow::gui::CoreProcess &primaryCore,
                                                deskflow::gui::MeshOutboundProcess &outbound)
{
  if (!isEnabled()) {
    stopOutbound(outbound);
    return;
  }

  if (primaryCore.mode() != Settings::CoreMode::Server || !primaryCore.isStarted()) {
    return;
  }

  const auto plan = currentPlan();
  if (!plan.listenOnDefaultPort || plan.outboundLinks.isEmpty()) {
    return;
  }

  const auto &link = plan.outboundLinks.first();
  const auto path = writeOutboundClientSettings(link.peer.host);
  if (outbound.isRunning()) {
    outbound.stop();
  }
  outbound.start(path);
}

void SymmetricMeshUseCase::stopOutbound(deskflow::gui::MeshOutboundProcess &outbound)
{
  outbound.stop();
}

} // namespace deskflow::gui::usecases