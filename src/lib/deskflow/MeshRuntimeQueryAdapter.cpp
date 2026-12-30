/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/MeshRuntimeAccess.h"

#include "common/Settings.h"
#include "deskflow/mesh/IMeshRuntimeQuery.h"

namespace deskflow::mesh {

namespace {

class MeshRuntimeQueryPort final : public IMeshRuntimeQuery
{
public:
  [[nodiscard]] MeshRuntimePlan runtimePlan() override
  {
    return MeshRuntimeAccess::currentPlan();
  }

  [[nodiscard]] StaticNodeRegistry loadRegistry() override
  {
    return MeshRuntimeAccess::loadRegistry();
  }

  [[nodiscard]] bool isMeshGroupConfigured() override
  {
    return MeshRuntimeAccess::isMeshGroupConfigured();
  }

  [[nodiscard]] bool symmetricMeshEnabled() const override
  {
    const auto meshFlag = Settings::value(Settings::Pairing::SymmetricMeshEnabled);
    return !meshFlag.isValid() || meshFlag.toBool();
  }
};

} // namespace

IMeshRuntimeQuery &meshRuntimeQuery()
{
  static MeshRuntimeQueryPort kPort;
  return kPort;
}

} // namespace deskflow::mesh