/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/mesh/IPeerMonitorCatalogStore.h"

namespace deskflow::common::adapters {

class SettingsPeerMonitorCatalogStore final : public deskflow::mesh::IPeerMonitorCatalogStore
{
public:
  void saveCatalogForPeer(const QString &peerScreenName,
                          const QVector<deskflow::mesh::ScreenCatalogEntry> &catalog) override;

  [[nodiscard]] QVector<deskflow::mesh::ScreenCatalogEntry> catalogForPeer(const QString &peerScreenName) const override;
};

} // namespace deskflow::common::adapters