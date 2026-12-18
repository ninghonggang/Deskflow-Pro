/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/mesh/MeshLayoutAuthority.h"

#include "deskflow/mesh/IScreenIdentity.h"
#include "platform/ScreenIdentityFactory.h"

namespace deskflow::mesh {

QString localMeshHostStableId(IScreenIdentity *screenIdentity)
{
  if (screenIdentity != nullptr) {
    return hostStableIdFromCatalog(screenIdentity->localScreenCatalog());
  }
  const auto identity = createScreenIdentity();
  if (!identity) {
    return {};
  }
  return hostStableIdFromCatalog(identity->localScreenCatalog());
}

bool isLocalLayoutAuthority(const MeshRuntimePlan &plan, const QString &localScreenName, const QString &localStableId)
{
  if (!plan.layoutAuthorityStableId.isEmpty()) {
    return !localStableId.isEmpty() && localStableId == plan.layoutAuthorityStableId;
  }
  return !localScreenName.isEmpty() &&
         localScreenName.compare(plan.layoutAuthorityScreenName, Qt::CaseInsensitive) == 0;
}

} // namespace deskflow::mesh