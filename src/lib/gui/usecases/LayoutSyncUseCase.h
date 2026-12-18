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
  /** Authority: place local extended monitors as extra grid computers when missing. */
  static bool syncLocalExtendedDisplaysToGrid(ServerConfig &config);
  /** Screen names for this machine's monitors on the layout grid (primary + extended). */
  [[nodiscard]] static QStringList localGridComputerNames(const ServerConfig &config);
  static bool applyAuthorityLayoutJson(ServerConfig &config, const QString &layoutJson);
  /** Reload layout keys from disk, apply to ServerConfig; returns true if grid changed. */
  static bool reloadAuthorityLayoutFromSettings(ServerConfig &config);
  /** Authority: snapshot grid → mesh layout store (bumps revision, notifies peers). */
  static bool persistAuthorityLayoutFromServerConfig(const ServerConfig &config);
  [[nodiscard]] static bool isLocalLayoutAuthority(const QString &authorityStableId);
  [[nodiscard]] static QString meshLayoutSyncStatusText();
};

} // namespace deskflow::gui::usecases