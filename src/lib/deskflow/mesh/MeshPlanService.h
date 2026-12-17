/*
 * Deskflow-Pro — mesh runtime plan assembly (domain application service)
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/mesh/MeshTypes.h"

namespace deskflow::mesh {

class MeshPlanService
{
public:
  [[nodiscard]] static bool isMeshGroupConfigured();
  [[nodiscard]] static MeshRuntimePlan runtimePlan();
};

} // namespace deskflow::mesh