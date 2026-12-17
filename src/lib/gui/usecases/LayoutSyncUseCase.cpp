/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "usecases/LayoutSyncUseCase.h"

#include "config/ServerConfig.h"
#include "deskflow/mesh/MeshLayoutAuthority.h"
#include "deskflow/mesh/SettingsLayoutStore.h"

#include <algorithm>

namespace deskflow::gui::usecases {

namespace {

bool applyLayoutToConfig(const deskflow::mesh::ScreenLayout &layout, ServerConfig &config)
{
  if (layout.placements.isEmpty()) {
    return false;
  }
  QVector<deskflow::mesh::ScreenPlacement> ordered = layout.placements;
  std::stable_sort(ordered.begin(), ordered.end(), [](const deskflow::mesh::ScreenPlacement &a,
                                                       const deskflow::mesh::ScreenPlacement &b) {
    if (a.virtualRect.x() == b.virtualRect.x()) {
      return a.virtualRect.y() < b.virtualRect.y();
    }
    return a.virtualRect.x() < b.virtualRect.x();
  });

  bool changed = false;
  for (int i = 1; i < ordered.size(); ++i) {
    const auto &placement = ordered.at(i);
    if (placement.screenName.isEmpty() || config.computerExists(placement.screenName)) {
      continue;
    }
    const int deltaX = placement.virtualRect.x() >= ordered.at(i - 1).virtualRect.x() ? 1 : -1;
    config.addClientAdjacent(placement.screenName, deltaX, 0);
    changed = true;
  }
  return changed;
}

} // namespace

bool LayoutSyncUseCase::applyCachedAuthorityLayout(ServerConfig &config)
{
  deskflow::mesh::SettingsLayoutStore store;
  const auto layout = store.currentLayout();
  if (!layout.has_value()) {
    return false;
  }
  return applyLayoutToConfig(*layout, config);
}

bool LayoutSyncUseCase::isLocalLayoutAuthority(const QString &authorityStableId)
{
  if (!deskflow::mesh::isLocalLayoutAuthority()) {
    return false;
  }
  if (authorityStableId.isEmpty()) {
    return true;
  }
  return deskflow::mesh::localMeshHostStableId() == authorityStableId;
}

} // namespace deskflow::gui::usecases