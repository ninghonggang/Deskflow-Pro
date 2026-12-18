/*
 * Deskflow-Pro — authoritative virtual monitor layout (ShareMouse-style)
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/mesh/IPeerMonitorCatalogStore.h"
#include "deskflow/mesh/ScreenLayout.h"
#include "deskflow/mesh/StaticNodeRegistry.h"

namespace deskflow::mesh {

class IScreenIdentity;

struct AuthorityLayoutBuildInput
{
  quint64 revisionBumpFromStore = 0;
  quint64 storeRevision = 0;
  QString localComputerName;
  StaticNodeRegistry registry;
  const IPeerMonitorCatalogStore *peerCatalog = nullptr;
  IScreenIdentity *screenIdentity = nullptr;
};

/** Build layout: display tiles per monitor + one mesh computer anchor per group peer. */
[[nodiscard]] ScreenLayout buildAuthorityLayoutFromEnvironment(const AuthorityLayoutBuildInput &input);

} // namespace deskflow::mesh