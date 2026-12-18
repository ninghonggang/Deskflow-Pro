/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "ports/ITopologyPort.h"

#include "common/Settings.h"
#include "usecases/LayoutSyncUseCase.h"

namespace deskflow::gui::ports {

namespace {
ServerConfigTopologyPort kDefaultTopologyPort;
}

ITopologyPort &topologyPort()
{
  return kDefaultTopologyPort;
}

bool ServerConfigTopologyPort::ensurePeerInServerGrid(ServerConfig &config, const QString &peerScreenName)
{
  const auto peer = peerScreenName.trimmed();
  if (peer.isEmpty()) {
    return false;
  }
  if (deskflow::gui::usecases::LayoutSyncUseCase::localExtendedDisplayNames(config).contains(
          peer, Qt::CaseInsensitive)) {
    return false;
  }
  if (config.computerExists(peer)) {
    return false;
  }

  const auto local = Settings::value(Settings::Core::ComputerName).toString().trimmed();
  int deltaColumn = 1;
  if (!local.isEmpty() && QString::compare(local, peer, Qt::CaseInsensitive) > 0) {
    deltaColumn = -1;
  }

  config.addClientAdjacent(peer, deltaColumn, 0);
  return true;
}

} // namespace deskflow::gui::ports