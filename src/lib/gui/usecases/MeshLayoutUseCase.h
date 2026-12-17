/*
 * Deskflow-Pro — ensure paired peer exists in server grid (G1/G2)
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "config/ServerConfig.h"

namespace deskflow::gui::usecases {

class MeshLayoutUseCase
{
public:
  /** Adds peer screen next to local server cell if missing. Returns true if grid changed. */
  static bool ensurePeerInGrid(ServerConfig &config, const QString &peerScreenName);
};

} // namespace deskflow::gui::usecases