/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/mesh/ScreenCatalogEntry.h"

#include <QVector>

class QString;

namespace deskflow::mesh {

class IPeerMonitorCatalogStore
{
public:
  virtual ~IPeerMonitorCatalogStore() = default;

  virtual void saveCatalogForPeer(const QString &peerScreenName, const QVector<ScreenCatalogEntry> &catalog) = 0;
  [[nodiscard]] virtual QVector<ScreenCatalogEntry> catalogForPeer(const QString &peerScreenName) const = 0;
};

} // namespace deskflow::mesh