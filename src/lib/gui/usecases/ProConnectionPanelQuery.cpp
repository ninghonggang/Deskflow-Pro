/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "usecases/ProConnectionPanelQuery.h"

#include "common/adapters/SettingsPeerEndpointStore.h"
#include "gui/config/ServerConfig.h"
#include "usecases/LayoutSyncUseCase.h"
#include "usecases/SymmetricMeshUseCase.h"

#include "common/Settings.h"

#include <QObject>
#include <QSet>

namespace deskflow::gui::usecases {

QStringList ProConnectionPanelQuery::topologyPeerNames(const ProConnectionPanelQueryInput &input)
{
  QStringList names;
  QSet<QString> seen;
  const QString localScreenName = input.localScreenName;
  const QStringList localGridList =
      input.serverConfig != nullptr ? LayoutSyncUseCase::localGridComputerNames(*input.serverConfig) : QStringList{};
  const QSet<QString> localGridNames(localGridList.begin(), localGridList.end());
  const auto add = [&](const QString &raw) {
    const auto name = raw.trimmed();
    if (name.isEmpty() || name.compare(localScreenName, Qt::CaseInsensitive) == 0) {
      return;
    }
    if (localGridNames.contains(name)) {
      return;
    }
    if (seen.contains(name)) {
      return;
    }
    seen.insert(name);
    names.append(name);
  };

  if (!input.groupPeerNames.isEmpty()) {
    for (const auto &name : input.groupPeerNames) {
      add(name);
    }
    return names;
  }

  if (SymmetricMeshUseCase::isEnabled()) {
    for (const auto &name : LayoutSyncUseCase::authorityMeshComputerNames()) {
      add(name);
    }
    if (!names.isEmpty()) {
      return names;
    }
  }

  add(deskflow::common::adapters::peerEndpointStore().snapshot().lastPeerScreenName);

  if (input.coreMode == Settings::CoreMode::Client) {
    const auto remoteHost = Settings::value(Settings::Client::RemoteHost).toString();
    if (!remoteHost.isEmpty() && names.isEmpty()) {
      add(remoteHost);
    }
  }
  return names;
}

QList<ProPeerRow> ProConnectionPanelQuery::peerRows(const ProConnectionPanelQueryInput &input)
{
  QList<ProPeerRow> rows;
  const auto hostForPeer = [&](const QString &screenName) -> QString {
    if (SymmetricMeshUseCase::isEnabled()) {
      for (const auto &link : SymmetricMeshUseCase::currentPlan().outboundLinks) {
        if (link.peer.screenName.compare(screenName, Qt::CaseInsensitive) == 0 && !link.peer.host.isEmpty()) {
          return link.peer.host.trimmed();
        }
      }
    }
    const auto lastHost = deskflow::common::adapters::peerEndpointStore().snapshot().effectivePeerHost();
    if (!lastHost.isEmpty()) {
      return lastHost;
    }
    return Settings::value(Settings::Client::RemoteHost).toString().trimmed();
  };

  const QStringList peers =
      !input.groupPeerNames.isEmpty() ? input.groupPeerNames : topologyPeerNames(input);

  for (const auto &name : peers) {
    ProPeerRow row;
    row.screenName = name;
    QStringList parts;
    const QString peerHost = hostForPeer(name);
    if (!peerHost.isEmpty() && !name.contains(QLatin1Char('.'))) {
      parts << peerHost;
    } else if (name.contains(QLatin1Char('.'))) {
      parts << name;
    }
    parts << QObject::tr("组内设备");
    if (!input.protocolSetting.isEmpty()) {
      QString protoLabel = input.protocolSetting;
      if (protoLabel.compare(QStringLiteral("barrier"), Qt::CaseInsensitive) == 0) {
        protoLabel = QObject::tr("键鼠共享");
      }
      parts << QObject::tr("协议 %1").arg(protoLabel);
    }
    row.detailLine = parts.join(QStringLiteral(" · "));
    rows.append(row);
  }
  return rows;
}

ConnectionDashboardViewModel ProConnectionPanelQuery::dashboardModel(const ProConnectionDashboardInput &input)
{
  ConnectionDashboardViewModel model;
  model.state = input.coreConnectionState;
  model.coreRunning = input.coreRunning;
  model.tlsEnabled = input.tlsEnabled;
  model.connectedPeerCount = input.connectedPeerCount;
  model.symmetricMesh = input.symmetricMesh;
  model.meshOutboundRunning = input.meshOutboundRunning;
  model.meshOutboundConnected = input.meshOutboundConnected;
  return model;
}

} // namespace deskflow::gui::usecases