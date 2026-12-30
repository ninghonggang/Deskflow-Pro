/*
 * Deskflow-Pro — active mesh connection strategy id (mesh domain port, MB-M3)
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include <QString>

namespace deskflow::mesh {

class IMeshConnectionStrategySelector
{
public:
  virtual ~IMeshConnectionStrategySelector() = default;
  [[nodiscard]] virtual QString strategyId(bool defaultSymmetricWhenEmpty) const = 0;
};

} // namespace deskflow::mesh