/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/mesh/IScreenIdentity.h"

#include <algorithm>

namespace deskflow::mesh {

QString hostStableIdFromCatalog(const QVector<ScreenCatalogEntry> &catalog)
{
  QString minId;
  for (const auto &entry : catalog) {
    if (entry.stableId.isEmpty()) {
      continue;
    }
    if (minId.isEmpty() || entry.stableId < minId) {
      minId = entry.stableId;
    }
  }
  return minId;
}

} // namespace deskflow::mesh