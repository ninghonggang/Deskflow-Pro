/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "usecases/LayoutSyncUseCase.h"

#include "common/Settings.h"
#include "config/ServerConfig.h"
#include "gui/config/Computer.h"
#include "deskflow/mesh/LayoutJsonCodec.h"
#include "deskflow/mesh/MeshLayoutAuthority.h"
#include "deskflow/mesh/MeshPlanService.h"
#include "deskflow/mesh/ScreenLayout.h"
#include "deskflow/mesh/SettingsLayoutStore.h"

#include <QObject>
#include <QSettings>

#include <algorithm>
#include <optional>

namespace deskflow::gui::usecases {

namespace {

bool applyLayoutToConfig(const deskflow::mesh::ScreenLayout &layout, ServerConfig &config)
{
  if (layout.placements.isEmpty()) {
    return false;
  }
  QVector<deskflow::mesh::ScreenPlacement> ordered = layout.placements;
  std::stable_sort(ordered.begin(), ordered.end(), [](const deskflow::mesh::ScreenPlacement &a,
                                                       const deskflow::mesh::ScreenPlacement &b) {
    if (a.virtualRect.x() == b.virtualRect.x()) {
      return a.virtualRect.y() < b.virtualRect.y();
    }
    return a.virtualRect.x() < b.virtualRect.x();
  });

  bool changed = false;
  for (int i = 1; i < ordered.size(); ++i) {
    const auto &placement = ordered.at(i);
    if (placement.screenName.isEmpty() || config.computerExists(placement.screenName)) {
      continue;
    }
    const int deltaX = placement.virtualRect.x() >= ordered.at(i - 1).virtualRect.x() ? 1 : -1;
    config.addClientAdjacent(placement.screenName, deltaX, 0);
    changed = true;
  }
  return changed;
}

std::optional<deskflow::mesh::ScreenLayout> captureLayoutFromServerConfig(const ServerConfig &config)
{
  const auto &list = config.computers();
  const int gridWidth = Settings::value(Settings::Server::GridWidth).toInt();
  if (gridWidth <= 0) {
    return std::nullopt;
  }

  deskflow::mesh::ScreenLayout layout;
  layout.layoutId = QStringLiteral("mesh-default");
  layout.displayName = QStringLiteral("Mesh group");
  layout.authorityStableId = deskflow::mesh::localMeshHostStableId();
  layout.revision = deskflow::mesh::SettingsLayoutStore().revision() + 1;

  static constexpr int kDefaultCellW = 1920;
  static constexpr int kDefaultCellH = 1080;

  for (int i = 0; i < list.size(); ++i) {
    const Computer &computer = list.at(i);
    if (computer.isNull()) {
      continue;
    }
    deskflow::mesh::ScreenPlacement placement;
    placement.screenName = computer.name();
    placement.isLocal = computer.isServer();
    const int col = i % gridWidth;
    const int row = i / gridWidth;
    placement.virtualRect = QRect(col * kDefaultCellW, row * kDefaultCellH, kDefaultCellW, kDefaultCellH);
    layout.placements.append(placement);
  }

  if (layout.placements.isEmpty()) {
    return std::nullopt;
  }
  return layout;
}

} // namespace

bool LayoutSyncUseCase::applyCachedAuthorityLayout(ServerConfig &config)
{
  deskflow::mesh::SettingsLayoutStore store;
  const auto layout = store.currentLayout();
  if (!layout.has_value()) {
    return false;
  }
  return applyLayoutToConfig(*layout, config);
}

bool LayoutSyncUseCase::applyAuthorityLayoutJson(ServerConfig &config, const QString &layoutJson)
{
  const auto layout = deskflow::mesh::LayoutJsonCodec::parse(layoutJson);
  if (!layout.has_value()) {
    return false;
  }
  return applyLayoutToConfig(*layout, config);
}

bool LayoutSyncUseCase::reloadAuthorityLayoutFromSettings(ServerConfig &config)
{
  QSettings fresh(Settings::settingsFile(), QSettings::IniFormat);
  fresh.sync();
  const auto json = fresh.value(Settings::Pairing::MeshAuthorityLayoutJson).toString();
  return applyAuthorityLayoutJson(config, json);
}

QString LayoutSyncUseCase::meshLayoutSyncStatusText()
{
  if (!deskflow::mesh::MeshPlanService::isMeshGroupConfigured()) {
    return {};
  }
  deskflow::mesh::SettingsLayoutStore store;
  const quint64 revision = store.revision();
  if (deskflow::mesh::isLocalLayoutAuthority()) {
    return QObject::tr("本机为组内布局权威（可编辑）。当前修订 %1").arg(revision);
  }
  if (revision == 0) {
    return QObject::tr("等待布局权威同步…");
  }
  return QObject::tr("布局只读，已与权威同步（修订 %1）。").arg(revision);
}

bool LayoutSyncUseCase::persistAuthorityLayoutFromServerConfig(const ServerConfig &config)
{
  if (!deskflow::mesh::isLocalLayoutAuthority()) {
    return false;
  }
  const auto layout = captureLayoutFromServerConfig(config);
  if (!layout.has_value()) {
    return false;
  }
  deskflow::mesh::SettingsLayoutStore().applyAuthorityLayout(*layout);
  return true;
}

bool LayoutSyncUseCase::isLocalLayoutAuthority(const QString &authorityStableId)
{
  if (!deskflow::mesh::isLocalLayoutAuthority()) {
    return false;
  }
  if (authorityStableId.isEmpty()) {
    return true;
  }
  return deskflow::mesh::localMeshHostStableId() == authorityStableId;
}

} // namespace deskflow::gui::usecases