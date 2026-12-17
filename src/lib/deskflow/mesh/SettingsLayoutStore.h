/*
 * Deskflow-Pro — QSettings-backed layout cache (W-02 v1)
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/mesh/ILayoutStore.h"

namespace deskflow::mesh {

class SettingsLayoutStore : public ILayoutStore
{
public:
  [[nodiscard]] std::optional<ScreenLayout> currentLayout() const override;
  [[nodiscard]] quint64 revision() const override;
  void applyAuthorityLayout(const ScreenLayout &layout) override;
  void clear() override;
};

} // namespace deskflow::mesh