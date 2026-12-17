/*
 * Deskflow-Pro — portable screen stable identity (W-01 port)
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/mesh/ScreenCatalogEntry.h"

#include <QRect>
#include <QString>
#include <QVector>

namespace deskflow::mesh {

/** OS-neutral port: enumerate physical displays and stable IDs (no wire I/O). */
class IScreenIdentity
{
public:
  virtual ~IScreenIdentity() = default;

  [[nodiscard]] virtual QVector<QString> localScreenStableIds() const = 0;
  [[nodiscard]] virtual QString screenNameForStableId(const QString &stableId) const = 0;
  [[nodiscard]] virtual QRect virtualGeometryForStableId(const QString &stableId) const = 0;
  [[nodiscard]] virtual QVector<ScreenCatalogEntry> localScreenCatalog() const = 0;
};

/** Lexicographic minimum screen stableId — mesh host id (USER_GOALS D-03). */
[[nodiscard]] QString hostStableIdFromCatalog(const QVector<ScreenCatalogEntry> &catalog);

} // namespace deskflow::mesh