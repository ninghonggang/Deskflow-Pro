/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "layout/ServerConfigLayoutCompiler.h"

#include "gui/config/ServerConfig.h"
#include "deskflow/mesh/MeshLayoutMeshRow.h"
#include "deskflow/mesh/ScreenLayout.h"

namespace deskflow::layout {

const ILayoutCompiler &defaultLayoutCompiler()
{
  static ServerConfigLayoutCompiler compiler;
  return compiler;
}

bool ServerConfigLayoutCompiler::compile(
    const deskflow::mesh::ScreenLayout &layout, ServerConfig &config, const LayoutCompileParams &params
) const
{
  if (layout.placements.isEmpty()) {
    return false;
  }

  const QStringList meshRow = deskflow::mesh::meshComputerNamesForRow(layout, params.localExtendedDisplays);
  if (meshRow.size() < 2) {
    return false;
  }

  config.absorbLocalExtendedScreensIntoServer(params.localComputerName, params.localExtendedDisplays);

  const int layoutRow = params.gridHeight > 0 ? params.gridHeight / 2 : 1;
  return config.arrangeComputersInGridRow(meshRow, layoutRow, params.localExtendedDisplays);
}

} // namespace deskflow::layout