/*
 * Deskflow-Pro — apply cached mesh layout to ServerConfig (W-02)
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "config/ServerConfig.h"

#include <QString>

namespace deskflow::gui::usecases {

class LayoutSyncUseCase
{
public:
  static bool applyCachedAuthorityLayout(ServerConfig &config);
  [[nodiscard]] static bool isLocalLayoutAuthority(const QString &authorityStableId);
};

} // namespace deskflow::gui::usecases