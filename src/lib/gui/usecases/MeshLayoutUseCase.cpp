/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "usecases/MeshLayoutUseCase.h"

#include "common/Settings.h"

namespace deskflow::gui::usecases {

bool MeshLayoutUseCase::ensurePeerInGrid(ServerConfig &config, const QString &peerScreenName)
{
  const auto peer = peerScreenName.trimmed();
  if (peer.isEmpty()) {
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

} // namespace deskflow::gui::usecases