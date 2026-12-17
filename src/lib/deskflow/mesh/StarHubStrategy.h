/*
 * Deskflow-Pro — fallback star (single listener)
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/mesh/IMeshConnectionStrategy.h"

namespace deskflow::mesh {

class StarHubStrategy final : public IMeshConnectionStrategy
{
public:
  explicit StarHubStrategy(QString hubScreenName);

  [[nodiscard]] QString strategyId() const override;
  [[nodiscard]] MeshRuntimePlan buildPlan(const INodeRegistry &registry) const override;

private:
  QString m_hubScreenName;
};

} // namespace deskflow::mesh