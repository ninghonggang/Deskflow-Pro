/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/mesh/MeshLayoutAuthority.h"

#include "common/Settings.h"
#include "deskflow/mesh/IScreenIdentity.h"
#include "deskflow/mesh/MeshPlanService.h"
#include "platform/ScreenIdentityFactory.h"

namespace deskflow::mesh {

QString localMeshHostStableId()
{
  const auto identity = createScreenIdentity();
  if (!identity) {
    return {};
  }
  return hostStableIdFromCatalog(identity->localScreenCatalog());
}

bool isLocalLayoutAuthority()
{
  if (!MeshPlanService::isMeshGroupConfigured()) {
    return false;
  }
  const auto plan = MeshPlanService::runtimePlan();
  if (!plan.layoutAuthorityStableId.isEmpty()) {
    const QString localId = localMeshHostStableId();
    return !localId.isEmpty() && localId == plan.layoutAuthorityStableId;
  }
  const QString localScreen = Settings::value(Settings::Core::ComputerName).toString().trimmed();
  return !localScreen.isEmpty() &&
         localScreen.compare(plan.layoutAuthorityScreenName, Qt::CaseInsensitive) == 0;
}

} // namespace deskflow::mesh