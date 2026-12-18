/*
 * Deskflow-Pro — mesh runtime plan assembly (domain application service)
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/mesh/MeshGroupConfig.h"
#include "deskflow/mesh/MeshTypes.h"

namespace deskflow::mesh {

class IMeshConnectionStrategy;

class MeshPlanService
{
public:
  [[nodiscard]] static bool isMeshGroupConfigured(const MeshGroupConfigView &config);
  [[nodiscard]] static MeshRuntimePlan runtimePlan(const StaticNodeRegistry &registry,
                                                   const IMeshConnectionStrategy &strategy);
};

} // namespace deskflow::mesh