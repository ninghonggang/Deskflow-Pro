/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/mesh/MeshPlanService.h"

#include "common/Settings.h"
#include "deskflow/mesh/MeshConnectionStrategyRegistry.h"
#include "deskflow/mesh/MeshGroupRegistryBuilder.h"
#include "deskflow/mesh/MeshOrchestrator.h"
#include "deskflow/mesh/LocalInputRouter.h"
#include "deskflow/pairing/PairingGroupKey.h"

namespace deskflow::mesh {

bool MeshPlanService::isMeshGroupConfigured()
{
  const auto meshFlag = Settings::value(Settings::Pairing::SymmetricMeshEnabled);
  if (meshFlag.isValid() && !meshFlag.toBool()) {
    return false;
  }

  const bool pairedGroup = deskflow::pairing::hasConfiguredGroupKey();
  if (pairedGroup && !Settings::value(Settings::Pairing::SymmetricMeshEnabled).isValid()) {
    Settings::setValue(Settings::Pairing::SymmetricMeshEnabled, true);
  }

  const auto registry = MeshGroupRegistryBuilder::buildFromSettings();
  return pairedGroup || !registry.groupPeers().isEmpty();
}

MeshRuntimePlan MeshPlanService::runtimePlan()
{
  if (!isMeshGroupConfigured()) {
    return {};
  }

  const auto registry = MeshGroupRegistryBuilder::buildFromSettings();
  IMeshConnectionStrategy *strategy = MeshConnectionStrategyRegistry::instance().activeStrategy();
  if (!strategy) {
    return {};
  }

  LocalInputRouter router(registry.localScreenName());
  MeshOrchestrator orchestrator(*strategy, registry, router);
  return orchestrator.runtimePlan();
}

} // namespace deskflow::mesh