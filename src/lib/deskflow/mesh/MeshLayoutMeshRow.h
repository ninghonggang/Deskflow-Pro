/*
 * Deskflow-Pro — mesh row computer names (MESH_PRODUCT_SPEC §5.2.1)
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/mesh/ScreenLayout.h"

#include <QStringList>

namespace deskflow::mesh {

//! MeshComputer names for grid row wiring; excludes DisplayTile and local extended aliases.
[[nodiscard]] QStringList meshComputerNamesForRow(const ScreenLayout &layout, const QStringList &localExtended);

} // namespace deskflow::mesh