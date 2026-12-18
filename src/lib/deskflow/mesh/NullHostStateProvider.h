/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/mesh/IHostStateProvider.h"

namespace deskflow::mesh {

class NullHostStateProvider final : public IHostStateProvider
{
public:
  [[nodiscard]] bool isDarkThemeActive() const override;
  [[nodiscard]] bool isScreensaverActive() const override;
  [[nodiscard]] bool acceptsRemoteInput() const override;
};

IHostStateProvider &defaultHostStateProvider();

} // namespace deskflow::mesh