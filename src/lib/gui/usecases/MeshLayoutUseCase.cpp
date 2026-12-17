/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "usecases/MeshLayoutUseCase.h"

#include "ports/ITopologyPort.h"

namespace deskflow::gui::usecases {

bool MeshLayoutUseCase::ensurePeerInGrid(ServerConfig &config, const QString &peerScreenName)
{
  return deskflow::gui::ports::topologyPort().ensurePeerInServerGrid(config, peerScreenName);
}

} // namespace deskflow::gui::usecases