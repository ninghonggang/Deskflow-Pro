/*
 * Deskflow-Pro — QSettings-backed layout cache (ILayoutStore adapter)
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/mesh/ILayoutStore.h"

namespace deskflow::common::adapters {

class SettingsLayoutStore final : public deskflow::mesh::ILayoutStore
{
public:
  [[nodiscard]] std::optional<deskflow::mesh::ScreenLayout> currentLayout() const override;

  [[nodiscard]] quint64 revision() const override;

  void applyAuthorityLayout(const deskflow::mesh::ScreenLayout &layout) override;

  void clear() override;
};

} // namespace deskflow::common::adapters