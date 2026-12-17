/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/mesh/INodeRegistry.h"
#include "deskflow/mesh/MeshTypes.h"

#include <QString>

namespace deskflow::mesh {

class IMeshConnectionStrategy
{
public:
  virtual ~IMeshConnectionStrategy() = default;

  [[nodiscard]] virtual QString strategyId() const = 0;
  [[nodiscard]] virtual MeshRuntimePlan buildPlan(const INodeRegistry &registry) const = 0;
};

} // namespace deskflow::mesh