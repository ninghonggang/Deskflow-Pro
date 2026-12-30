/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/MeshRuntimeAccess.h"

#include "common/Settings.h"
#include "common/adapters/QtLocalAddressProbe.h"
#include "common/adapters/SettingsMeshGroupConfigSource.h"
#include "common/adapters/SettingsMeshStrategySelector.h"
#include "deskflow/mesh/MeshConnectionStrategyRegistry.h"
#include "deskflow/mesh/MeshPlanService.h"

namespace deskflow::mesh {

void MeshRuntimeAccess::migrateLegacyMeshSettings()
{
  deskflow::common::adapters::meshGroupConfigSource().migrateLegacyMeshSettings();
}

MeshGroupConfigView MeshRuntimeAccess::loadConfigView()
{
  static const deskflow::common::adapters::QtLocalAddressProbe kProbe;
  return deskflow::common::adapters::meshGroupConfigSource().loadConfigView(kProbe);
}

StaticNodeRegistry MeshRuntimeAccess::loadRegistry()
{
  static const deskflow::common::adapters::QtLocalAddressProbe kProbe;
  return deskflow::common::adapters::meshGroupConfigSource().buildRegistry(kProbe);
}

bool MeshRuntimeAccess::isMeshGroupConfigured()
{
  migrateLegacyMeshSettings();
  return MeshPlanService::isMeshGroupConfigured(loadConfigView());
}

QString MeshRuntimeAccess::connectionStrategyId()
{
  const auto meshFlag = Settings::value(Settings::Pairing::SymmetricMeshEnabled);
  const bool symmetricDefault = !meshFlag.isValid() || meshFlag.toBool();
  return deskflow::common::adapters::meshConnectionStrategySelector().strategyId(symmetricDefault);
}

MeshRuntimePlan MeshRuntimeAccess::currentPlan()
{
  if (!isMeshGroupConfigured()) {
    return {};
  }
  ensureMeshConnectionStrategiesRegistered();
  auto *strategy = MeshConnectionStrategyRegistry::instance().resolveStrategy(connectionStrategyId());
  if (strategy == nullptr) {
    return {};
  }
  return MeshPlanService::runtimePlan(loadRegistry(), *strategy);
}

} // namespace deskflow::mesh