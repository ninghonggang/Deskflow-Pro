/*
 * Deskflow-Pro — ShareMouse-style symmetric topology plan
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/mesh/IMeshConnectionStrategy.h"

namespace deskflow::mesh {

class SymmetricListenAndDialStrategy final : public IMeshConnectionStrategy
{
public:
  [[nodiscard]] QString strategyId() const override;
  [[nodiscard]] MeshRuntimePlan buildPlan(const INodeRegistry &registry) const override;

private:
  static QString electLayoutAuthority(const INodeRegistry &registry);
  static QString electLayoutAuthorityStableId(const INodeRegistry &registry);
};

} // namespace deskflow::mesh