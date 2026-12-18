/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/mesh/MeshInfrastructureServices.h"

namespace deskflow::mesh {

namespace {

ILayoutStore *g_layoutStore = nullptr;
IPeerMonitorCatalogStore *g_peerCatalogStore = nullptr;
std::function<bool()> g_isMeshGroupConfigured;

} // namespace

void installMeshInfrastructureServices(
    ILayoutStore &layoutStore, IPeerMonitorCatalogStore &peerCatalog, std::function<bool()> isMeshGroupConfigured
)
{
  g_layoutStore = &layoutStore;
  g_peerCatalogStore = &peerCatalog;
  g_isMeshGroupConfigured = std::move(isMeshGroupConfigured);
}

ILayoutStore *layoutStore()
{
  return g_layoutStore;
}

IPeerMonitorCatalogStore *peerMonitorCatalogStore()
{
  return g_peerCatalogStore;
}

bool meshGroupConfigured()
{
  return g_isMeshGroupConfigured && g_isMeshGroupConfigured();
}

} // namespace deskflow::mesh