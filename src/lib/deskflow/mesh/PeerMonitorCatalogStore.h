/*
 * Deskflow-Pro — persisted peer monitor catalogs (W-01 / W-02)
 */

#pragma once

#include "deskflow/mesh/ScreenCatalogEntry.h"

#include <QVector>

namespace deskflow::mesh {

class PeerMonitorCatalogStore
{
public:
  static void saveCatalogForPeer(const QString &peerScreenName, const QVector<ScreenCatalogEntry> &catalog);
  [[nodiscard]] static QVector<ScreenCatalogEntry> catalogForPeer(const QString &peerScreenName);
};

} // namespace deskflow::mesh