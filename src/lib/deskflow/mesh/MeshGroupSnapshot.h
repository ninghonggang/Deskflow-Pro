/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include <QString>
#include <QStringList>

namespace deskflow::mesh {

struct MeshGroupSnapshot
{
  QString localScreenName;
  QString peerHost;
  QString peerScreenName;
  QStringList recentRemoteHosts;
};

} // namespace deskflow::mesh