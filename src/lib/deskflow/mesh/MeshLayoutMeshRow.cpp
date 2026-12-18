/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/mesh/MeshLayoutMeshRow.h"

#include <algorithm>

namespace deskflow::mesh {

QStringList meshComputerNamesForRow(const ScreenLayout &layout, const QStringList &localExtended)
{
  QVector<ScreenPlacement> ordered;
  ordered.reserve(layout.placements.size());
  for (const auto &placement : layout.placements) {
    if (placement.kind == ScreenPlacementKind::DisplayTile) {
      continue;
    }
    if (localExtended.contains(placement.screenName, Qt::CaseInsensitive)) {
      continue;
    }
    ordered.append(placement);
  }
  if (ordered.size() < 2) {
    return {};
  }
  std::stable_sort(ordered.begin(), ordered.end(), [](const ScreenPlacement &a, const ScreenPlacement &b) {
    if (a.virtualRect.x() == b.virtualRect.x()) {
      return a.virtualRect.y() < b.virtualRect.y();
    }
    return a.virtualRect.x() < b.virtualRect.x();
  });

  QStringList meshRow;
  for (const auto &placement : ordered) {
    const QString name = placement.screenName.trimmed();
    if (name.isEmpty() || localExtended.contains(name, Qt::CaseInsensitive)) {
      continue;
    }
    meshRow.append(name);
  }
  meshRow.removeDuplicates();
  return meshRow.size() < 2 ? QStringList{} : meshRow;
}

} // namespace deskflow::mesh