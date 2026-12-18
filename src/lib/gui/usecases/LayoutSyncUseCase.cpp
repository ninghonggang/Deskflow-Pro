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

#include <QGuiApplication>
#include <QObject>
#include <QRegularExpression>
#include <QScreen>
#include <QSet>
#include <QSettings>
#include <QStringList>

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

QString extendedDisplayComputerName(const QString &localName, int displayIndex, QScreen *screen,
                                      const ServerConfig &config)
{
  QString candidate;
  if (screen != nullptr) {
    candidate = screen->name().trimmed();
    candidate.replace(QRegularExpression(QStringLiteral(R"([\s/\\]+)")), QStringLiteral("-"));
    if (candidate.isEmpty() || candidate == localName) {
      candidate.clear();
    }
  }
  if (candidate.isEmpty()) {
    candidate = QObject::tr("%1-显示器%2").arg(localName).arg(displayIndex);
  }
  if (!config.computerExists(candidate)) {
    return candidate;
  }
  candidate = QObject::tr("%1-显示器%2").arg(localName).arg(displayIndex);
  if (!config.computerExists(candidate)) {
    return candidate;
  }
  return QObject::tr("%1-屏%2").arg(localName).arg(displayIndex);
}

QString localScreenComputerName(const QString &localName, int displayIndex, QScreen *screen, bool isPrimary,
                                const ServerConfig &config)
{
  if (isPrimary) {
    return localName;
  }
  if (screen != nullptr) {
    const QString raw = screen->name().trimmed();
    if (!raw.isEmpty()) {
      if (config.computerExists(raw)) {
        return raw;
      }
      QString slug = raw;
      slug.replace(QRegularExpression(QStringLiteral(R"([\s/\\]+)")), QStringLiteral("-"));
      if (!slug.isEmpty() && config.computerExists(slug)) {
        return slug;
      }
      if (!slug.isEmpty() && slug != localName && !config.computerExists(slug)) {
        return slug;
      }
    }
  }
  return extendedDisplayComputerName(localName, displayIndex, screen, config);
}

qint64 meshVirtualXForScreen(const QString &screenName, const std::optional<deskflow::mesh::ScreenLayout> &layout)
{
  if (!layout.has_value()) {
    return 0;
  }
  for (const auto &placement : layout->placements) {
    if (placement.screenName == screenName) {
      return placement.virtualRect.x();
    }
  }
  return 0;
}

QStringList collectLocalGridComputerNames(const ServerConfig &config)
{
  const QString localName = Settings::value(Settings::Core::ComputerName).toString().trimmed();
  if (localName.isEmpty()) {
    return {};
  }

  QScreen *primary = QGuiApplication::primaryScreen();
  QList<QScreen *> sortedScreens;
  for (auto *screen : QGuiApplication::screens()) {
    if (screen != nullptr) {
      sortedScreens.append(screen);
    }
  }
  std::sort(sortedScreens.begin(), sortedScreens.end(), [](const QScreen *a, const QScreen *b) {
    const QRect ga = a->geometry();
    const QRect gb = b->geometry();
    if (ga.left() != gb.left()) {
      return ga.left() < gb.left();
    }
    return ga.top() < gb.top();
  });

  QStringList ordered;
  int displayIndex = 1;
  for (auto *screen : sortedScreens) {
    const bool isPrimary = (screen == primary);
    const QString name = localScreenComputerName(localName, displayIndex, screen, isPrimary, config);
    if (!isPrimary) {
      ++displayIndex;
    }
    ordered.append(name);
  }
  if (ordered.isEmpty()) {
    ordered.append(localName);
  }
  return ordered;
}

} // namespace

QStringList LayoutSyncUseCase::localGridComputerNames(const ServerConfig &config)
{
  return collectLocalGridComputerNames(config);
}

bool LayoutSyncUseCase::syncLocalExtendedDisplaysToGrid(ServerConfig &config)
{
  const QString localName = Settings::value(Settings::Core::ComputerName).toString().trimmed();
  if (localName.isEmpty()) {
    return false;
  }

  const int gridHeight = Settings::value(Settings::Server::GridHeight).toInt();
  const int layoutRow = gridHeight > 0 ? gridHeight / 2 : 1;

  QStringList ordered = collectLocalGridComputerNames(config);
  QSet<QString> localNames;
  for (const auto &name : ordered) {
    localNames.insert(name);
  }

  QStringList remotes;
  const ServerConfig &gridSnapshot = config;
  for (const Computer &computer : gridSnapshot.computers()) {
    if (computer.isNull() || localNames.contains(computer.name())) {
      continue;
    }
    remotes.append(computer.name());
  }

  const auto meshLayout = deskflow::mesh::SettingsLayoutStore().currentLayout();
  std::sort(remotes.begin(), remotes.end(), [&](const QString &a, const QString &b) {
    const qint64 xa = meshVirtualXForScreen(a, meshLayout);
    const qint64 xb = meshVirtualXForScreen(b, meshLayout);
    if (xa != xb) {
      return xa < xb;
    }
    return QString::localeAwareCompare(a, b) < 0;
  });
  ordered.append(remotes);

  return config.arrangeComputersInGridRow(ordered, layoutRow);
}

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