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
  /**
   * DisplayTile policy (MESH_PRODUCT_SPEC §5.2.1): extended monitors → local aliases only;
   * barrier grid row = group MeshComputers. Call before persisting server config.
   */
  static bool syncLocalExtendedDisplaysToGrid(ServerConfig &config);
  /** Names of this machine's extended displays (not mesh computers). */
  [[nodiscard]] static QStringList localExtendedDisplayNames(const ServerConfig &config);
  /** Local primary + extended names (exclude from peer topology). */
  [[nodiscard]] static QStringList localGridComputerNames(const ServerConfig &config);
  static bool applyAuthorityLayoutJson(ServerConfig &config, const QString &layoutJson);
  /** Reload layout keys from disk, apply to ServerConfig; returns true if grid changed. */
  static bool reloadAuthorityLayoutFromSettings(ServerConfig &config);
  /** Authority: snapshot grid → mesh layout store (bumps revision, notifies peers). */
  static bool persistAuthorityLayoutFromServerConfig(const ServerConfig &config);
  [[nodiscard]] static bool isLocalLayoutAuthority(const QString &authorityStableId);
  [[nodiscard]] static QString meshLayoutSyncStatusText();
  /** Peer computer names from authoritative layout (excludes local + display tiles). */
  [[nodiscard]] static QStringList authorityMeshComputerNames();
};

} // namespace deskflow::gui::usecases