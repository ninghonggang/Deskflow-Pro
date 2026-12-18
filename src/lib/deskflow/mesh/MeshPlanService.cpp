/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/mesh/MeshPlanService.h"

#include "deskflow/mesh/IMeshConnectionStrategy.h"
#include "deskflow/mesh/LocalInputRouter.h"
#include "deskflow/mesh/MeshOrchestrator.h"

namespace deskflow::mesh {

bool MeshPlanService::isMeshGroupConfigured(const MeshGroupConfigView &config)
{
  if (config.symmetricMeshEnabled.has_value() && !*config.symmetricMeshEnabled) {
    return false;
  }
  return config.hasGroupKey || !config.registry.groupPeers().isEmpty();
}

MeshRuntimePlan MeshPlanService::runtimePlan(const StaticNodeRegistry &registry, const IMeshConnectionStrategy &strategy)
{
  LocalInputRouter router(registry.localScreenName());
  MeshOrchestrator orchestrator(strategy, registry, router);
  return orchestrator.runtimePlan();
}

} // namespace deskflow::mesh