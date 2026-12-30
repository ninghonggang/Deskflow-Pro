/*
 * Deskflow-Pro — mesh runtime glue (Settings/adapters); lives outside mesh/ for arch-lint.
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/mesh/MeshGroupConfig.h"
#include "deskflow/mesh/MeshTypes.h"
#include "deskflow/mesh/StaticNodeRegistry.h"

namespace deskflow::mesh {

class IMeshRuntimeQuery;

class MeshRuntimeAccess
{
public:
  static void migrateLegacyMeshSettings();

  [[nodiscard]] static MeshGroupConfigView loadConfigView();
  [[nodiscard]] static StaticNodeRegistry loadRegistry();
  [[nodiscard]] static bool isMeshGroupConfigured();
  [[nodiscard]] static MeshRuntimePlan currentPlan();
  [[nodiscard]] static QString connectionStrategyId();
};

[[nodiscard]] IMeshRuntimeQuery &meshRuntimeQuery();

} // namespace deskflow::mesh