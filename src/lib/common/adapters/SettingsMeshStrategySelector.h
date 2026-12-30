/*
 * Deskflow-Pro — QSettings-backed @ref IMeshConnectionStrategySelector
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/mesh/IMeshConnectionStrategySelector.h"

namespace deskflow::common::adapters {

class SettingsMeshStrategySelector final : public deskflow::mesh::IMeshConnectionStrategySelector
{
public:
  [[nodiscard]] QString strategyId(bool defaultSymmetricWhenEmpty) const override;
};

[[nodiscard]] const deskflow::mesh::IMeshConnectionStrategySelector &meshConnectionStrategySelector();

} // namespace deskflow::common::adapters