/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "common/adapters/SettingsMeshStrategySelector.h"

#include "common/Settings.h"

namespace deskflow::common::adapters {

QString SettingsMeshStrategySelector::strategyId(bool defaultSymmetricWhenEmpty) const
{
  const auto stored = Settings::value(Settings::Pairing::MeshConnectionStrategyId).toString();
  if (!stored.isEmpty()) {
    return stored;
  }
  return defaultSymmetricWhenEmpty ? QStringLiteral("symmetric-listen-dial") : QStringLiteral("star-hub");
}

const deskflow::mesh::IMeshConnectionStrategySelector &meshConnectionStrategySelector()
{
  static SettingsMeshStrategySelector kSelector;
  return kSelector;
}

} // namespace deskflow::common::adapters