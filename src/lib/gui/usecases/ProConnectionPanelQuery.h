/*
 * Deskflow-Pro — L-6 connection panel data (no QWidget logic)
 */

#pragma once

#include "ConnectionDashboardUseCase.h"
#include "ProConnectionPanelUseCase.h"

#include <QList>
#include <QString>
#include <QStringList>

#include "common/Enums.h"
#include "common/Settings.h"

class ServerConfig;

namespace deskflow::gui::usecases {

struct ProConnectionPanelQueryInput
{
  QStringList groupPeerNames;
  QString localScreenName;
  QString protocolSetting;
  const ServerConfig *serverConfig = nullptr;
  Settings::CoreMode coreMode = Settings::CoreMode::Server;
};

struct ProConnectionDashboardInput
{
  deskflow::core::ConnectionState coreConnectionState = deskflow::core::ConnectionState::Disconnected;
  bool coreRunning = false;
  bool tlsEnabled = false;
  int connectedPeerCount = 0;
  bool symmetricMesh = false;
  bool meshOutboundRunning = false;
  bool meshOutboundConnected = false;
};

class ProConnectionPanelQuery
{
public:
  static QList<ProPeerRow> peerRows(const ProConnectionPanelQueryInput &input);
  static QStringList topologyPeerNames(const ProConnectionPanelQueryInput &input);
  static ConnectionDashboardViewModel dashboardModel(const ProConnectionDashboardInput &input);
};

} // namespace deskflow::gui::usecases