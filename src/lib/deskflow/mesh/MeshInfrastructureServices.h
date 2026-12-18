/*
 * Deskflow-Pro — runtime adapters installed by GUI before core wire-up
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/mesh/ILayoutStore.h"
#include "deskflow/mesh/IPeerMonitorCatalogStore.h"

#include <functional>

namespace deskflow::mesh {

void installMeshInfrastructureServices(
    ILayoutStore &layoutStore, IPeerMonitorCatalogStore &peerCatalog,
    std::function<bool()> isMeshGroupConfigured
);

[[nodiscard]] ILayoutStore *layoutStore();
[[nodiscard]] IPeerMonitorCatalogStore *peerMonitorCatalogStore();
[[nodiscard]] bool meshGroupConfigured();

} // namespace deskflow::mesh