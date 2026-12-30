/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "common/adapters/SettingsLayoutPeerInference.h"

#include "common/adapters/SettingsLayoutStore.h"

namespace deskflow::common::adapters {

QString SettingsLayoutPeerInference::inferPeerScreenName(const QString &localScreenName) const
{
  if (localScreenName.trimmed().isEmpty()) {
    return {};
  }
  const auto layout = SettingsLayoutStore().currentLayout();
  if (!layout.has_value()) {
    return {};
  }
  for (const auto &placement : layout->placements) {
    const auto name = placement.hostComputerName.trimmed();
    if (name.isEmpty() || name.compare(localScreenName, Qt::CaseInsensitive) == 0) {
      continue;
    }
    return name;
  }
  return {};
}

const deskflow::layout::ILayoutPeerInference &layoutPeerInference()
{
  static SettingsLayoutPeerInference kInference;
  return kInference;
}

} // namespace deskflow::common::adapters