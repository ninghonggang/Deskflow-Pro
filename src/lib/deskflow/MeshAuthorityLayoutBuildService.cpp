/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/MeshAuthorityLayoutBuildService.h"

#include "common/Settings.h"
#include "common/adapters/SettingsLayoutStore.h"
#include "common/adapters/SettingsPeerMonitorCatalogStore.h"
#include "deskflow/MeshRuntimeAccess.h"
#include "deskflow/mesh/IMeshRuntimeQuery.h"
#include "deskflow/mesh/IScreenIdentity.h"
#include "deskflow/mesh/MeshAuthorityLayoutBuilder.h"
#include "platform/ScreenIdentityFactory.h"

namespace deskflow::mesh {

ScreenLayout buildAuthorityLayoutFromSettings(quint64 revisionBumpFromStore)
{
  static deskflow::common::adapters::SettingsPeerMonitorCatalogStore kPeerCatalog;
  deskflow::common::adapters::SettingsLayoutStore store;

  const auto identity = createScreenIdentity();
  AuthorityLayoutBuildInput input{
      revisionBumpFromStore,
      store.revision(),
      Settings::value(Settings::Core::ComputerName).toString().trimmed(),
      deskflow::mesh::meshRuntimeQuery().loadRegistry(),
      &kPeerCatalog,
      identity.get(),
  };
  return buildAuthorityLayoutFromEnvironment(input);
}

} // namespace deskflow::mesh