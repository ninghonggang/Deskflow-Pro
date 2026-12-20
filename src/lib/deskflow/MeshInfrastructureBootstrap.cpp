/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/mesh/MeshInfrastructureBootstrap.h"

#include "common/adapters/SettingsLayoutStore.h"
#include "common/adapters/SettingsPeerMonitorCatalogStore.h"
#include "deskflow/MeshRuntimeAccess.h"
#include "deskflow/mesh/MeshInfrastructureServices.h"

namespace deskflow::mesh {

void ensureMeshInfrastructureInstalled()
{
  static deskflow::common::adapters::SettingsLayoutStore s_layoutStore;
  static deskflow::common::adapters::SettingsPeerMonitorCatalogStore s_peerCatalog;
  static bool s_installed = false;
  if (s_installed) {
    return;
  }
  s_installed = true;
  MeshRuntimeAccess::migrateLegacyMeshSettings();
  installMeshInfrastructureServices(s_layoutStore, s_peerCatalog,
                                    [] { return MeshRuntimeAccess::isMeshGroupConfigured(); });
}

} // namespace deskflow::mesh