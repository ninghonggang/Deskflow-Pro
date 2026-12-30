/*
 * Deskflow-Pro — symmetric mesh runtime plan/registry (mesh domain port)
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/mesh/MeshRuntime.h"
#include "deskflow/mesh/StaticNodeRegistry.h"

namespace deskflow::mesh {

class IMeshRuntimeQuery
{
public:
  virtual ~IMeshRuntimeQuery() = default;

  [[nodiscard]] virtual MeshRuntimePlan runtimePlan() = 0;
  [[nodiscard]] virtual StaticNodeRegistry loadRegistry() = 0;
  [[nodiscard]] virtual bool isMeshGroupConfigured() = 0;
  [[nodiscard]] virtual bool symmetricMeshEnabled() const = 0;
};

} // namespace deskflow::mesh