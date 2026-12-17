/*
 * Deskflow-Pro — layout persistence port (W-02)
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/mesh/ScreenLayout.h"

#include <optional>

namespace deskflow::mesh {

class ILayoutStore
{
public:
  virtual ~ILayoutStore() = default;

  [[nodiscard]] virtual std::optional<ScreenLayout> currentLayout() const = 0;
  [[nodiscard]] virtual quint64 revision() const = 0;
  virtual void applyAuthorityLayout(const ScreenLayout &layout) = 0;
  virtual void clear() = 0;
};

} // namespace deskflow::mesh