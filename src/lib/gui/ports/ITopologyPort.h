/*
 * Deskflow-Pro — server grid / layout topology port (GUI layer)
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "config/ServerConfig.h"

#include <QString>

namespace deskflow::gui::ports {

class ITopologyPort
{
public:
  virtual ~ITopologyPort() = default;

  /** Ensures peer screen exists in server grid with a sensible adjacent link. */
  virtual bool ensurePeerInServerGrid(ServerConfig &config, const QString &peerScreenName) = 0;
};

class ServerConfigTopologyPort final : public ITopologyPort
{
public:
  bool ensurePeerInServerGrid(ServerConfig &config, const QString &peerScreenName) override;
};

ITopologyPort &topologyPort();

} // namespace deskflow::gui::ports