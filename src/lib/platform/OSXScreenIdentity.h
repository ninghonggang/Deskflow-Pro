/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/mesh/IScreenIdentity.h"

namespace deskflow::mesh {

class OSXScreenIdentity : public IScreenIdentity
{
public:
  [[nodiscard]] QVector<QString> localScreenStableIds() const override;
  [[nodiscard]] QString screenNameForStableId(const QString &stableId) const override;
  [[nodiscard]] QRect virtualGeometryForStableId(const QString &stableId) const override;
  [[nodiscard]] QVector<ScreenCatalogEntry> localScreenCatalog() const override;
};

} // namespace deskflow::mesh