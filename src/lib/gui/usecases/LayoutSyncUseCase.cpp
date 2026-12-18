/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "usecases/LayoutSyncUseCase.h"

#include "common/Settings.h"
#include "config/ServerConfig.h"
#include "gui/config/Computer.h"
#include "deskflow/mesh/LayoutJsonCodec.h"
#include "deskflow/mesh/MeshAuthorityLayoutBuilder.h"
#include "deskflow/mesh/MeshLayoutAuthority.h"
#include "deskflow/mesh/MeshPlanService.h"
#include "deskflow/mesh/ScreenLayout.h"
#include "deskflow/mesh/SettingsLayoutStore.h"

#include <QGuiApplication>
#include <QObject>
#include <QRegularExpression>
#include <QScreen>
#include <QSet>
#include <QDateTime>
#include <QSettings>
#include <QStringList>

#include <algorithm>
#include <optional>

namespace deskflow::gui::usecases {

namespace {

QStringList collectLocalExtendedDisplayNames(const ServerConfig &config);
QStringList collectLocalGridComputerNames(const ServerConfig &config);

bool applyLayoutToConfig(const deskflow::mesh::ScreenLayout &layout, ServerConfig &config)
{
  if (layout.placements.isEmpty()) {
    return false;
  }
  const QStringList localExtended = collectLocalExtendedDisplayNames(config);

  QVector<deskflow::mesh::ScreenPlacement> ordered;
  ordered.reserve(layout.placements.size());
  for (const auto &placement : layout.placements) {
    if (placement.kind == deskflow::mesh::ScreenPlacementKind::DisplayTile) {
      continue;
    }
    if (localExtended.contains(placement.screenName, Qt::CaseInsensitive)) {
      continue;
    }
    ordered.append(placement);
  }
  if (ordered.size() < 2) {
    return false;
  }
  std::stable_sort(ordered.begin(), ordered.end(), [](const deskflow::mesh::ScreenPlacement &a,
                                                       const deskflow::mesh::ScreenPlacement &b) {
    if (a.virtualRect.x() == b.virtualRect.x()) {
      return a.virtualRect.y() < b.virtualRect.y();
    }
    return a.virtualRect.x() < b.virtualRect.x();
  });

  QStringList meshRow;
  for (const auto &placement : ordered) {
    const QString name = placement.screenName.trimmed();
    if (name.isEmpty() || localExtended.contains(name, Qt::CaseInsensitive)) {
      continue;
    }
    meshRow.append(name);
  }
  meshRow.removeDuplicates();
  if (meshRow.size() < 2) {
    return false;
  }

  const QString localName = Settings::value(Settings::Core::ComputerName).toString().trimmed();
  config.absorbLocalExtendedScreensIntoServer(localName, localExtended);

  const int gridHeight = Settings::value(Settings::Server::GridHeight).toInt();
  const int layoutRow = gridHeight > 0 ? gridHeight / 2 : 1;
  return config.arrangeComputersInGridRow(meshRow, layoutRow, localExtended);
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

  const QStringList localExtended = collectLocalExtendedDisplayNames(config);

  for (int i = 0; i < list.size(); ++i) {
    const Computer &computer = list.at(i);
    if (computer.isNull()) {
      continue;
    }
    if (localExtended.contains(computer.name(), Qt::CaseInsensitive)) {
      continue;
    }
    deskflow::mesh::ScreenPlacement placement;
    placement.kind = deskflow::mesh::ScreenPlacementKind::MeshComputer;
    placement.screenName = computer.name();
    placement.hostComputerName = computer.name();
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
    if (placement.kind != deskflow::mesh::ScreenPlacementKind::MeshComputer) {
      continue;
    }
    if (placement.screenName == screenName) {
      return placement.virtualRect.x();
    }
  }
  return 0;
}

QStringList collectLocalExtendedDisplayNames(const ServerConfig &config)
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

  QStringList extended;
  int displayIndex = 1;
  for (auto *screen : sortedScreens) {
    const bool isPrimary = (screen == primary);
    const QString name = localScreenComputerName(localName, displayIndex, screen, isPrimary, config);
    if (!isPrimary) {
      extended.append(name);
      ++displayIndex;
    }
  }
  return extended;
}

QStringList collectLocalGridComputerNames(const ServerConfig &config)
{
  const QString localName = Settings::value(Settings::Core::ComputerName).toString().trimmed();
  if (localName.isEmpty()) {
    return {};
  }
  QStringList names;
  names.append(localName);
  names.append(collectLocalExtendedDisplayNames(config));
  return names;
}

} // namespace

QStringList LayoutSyncUseCase::localExtendedDisplayNames(const ServerConfig &config)
{
  return collectLocalExtendedDisplayNames(config);
}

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

  const QStringList localExtended = collectLocalExtendedDisplayNames(config);
  bool changed = config.absorbLocalExtendedScreensIntoServer(localName, localExtended);

  QSet<QString> localOnly;
  localOnly.insert(localName);
  for (const auto &name : localExtended) {
    localOnly.insert(name);
  }

  QStringList remotes;
  const ServerConfig &gridSnapshot = config;
  for (const Computer &computer : gridSnapshot.computers()) {
    if (computer.isNull() || localOnly.contains(computer.name())) {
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

  QStringList meshRow;
  meshRow.append(localName);
  meshRow.append(remotes);

  if (config.arrangeComputersInGridRow(meshRow, layoutRow, localExtended)) {
    changed = true;
  }
  return changed;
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
  bool changed = applyAuthorityLayoutJson(config, json);
  if (syncLocalExtendedDisplaysToGrid(config)) {
    changed = true;
  }
  return changed;
}

QString LayoutSyncUseCase::meshLayoutSyncStatusText()
{
  if (!deskflow::mesh::MeshPlanService::isMeshGroupConfigured()) {
    return {};
  }
  deskflow::mesh::SettingsLayoutStore store;
  const quint64 revision = store.revision();
  const auto layout = deskflow::mesh::SettingsLayoutStore().currentLayout();
  const QString source =
      layout.has_value() && layout->editSource == deskflow::mesh::LayoutEditSource::Manual
      ? QObject::tr("手工")
      : QObject::tr("默认");
  const qint64 modifiedAt =
      layout.has_value() ? static_cast<qint64>(layout->modifiedAtUtcMs) : 0;
  const QString time =
      modifiedAt > 0
      ? QDateTime::fromMSecsSinceEpoch(modifiedAt).toString(QStringLiteral("yyyy-MM-dd hh:mm:ss"))
      : QObject::tr("未知");

  if (revision == 0) {
    return QObject::tr("等待对端布局同步…");
  }
  return QObject::tr("布局修订 %1 · %2 · 更新于 %3（连接后两端版本与时间对齐）").arg(revision).arg(source).arg(time);
}

bool LayoutSyncUseCase::persistAuthorityLayoutFromServerConfig(const ServerConfig &config)
{
  if (!deskflow::mesh::MeshPlanService::isMeshGroupConfigured()) {
    return false;
  }
  ServerConfig &mutableConfig = const_cast<ServerConfig &>(config);
  syncLocalExtendedDisplaysToGrid(mutableConfig);
  deskflow::mesh::SettingsLayoutStore store;
  deskflow::mesh::ScreenLayout layout;
  if (const auto captured = captureLayoutFromServerConfig(mutableConfig)) {
    layout = *captured;
  } else {
    layout = deskflow::mesh::buildAuthorityLayoutFromEnvironment(store.revision());
  }
  layout.editSource = deskflow::mesh::LayoutEditSource::Manual;
  layout.modifiedAtUtcMs = static_cast<quint64>(QDateTime::currentMSecsSinceEpoch());
  if (layout.revision <= store.revision()) {
    layout.revision = store.revision() + 1;
  }
  store.applyAuthorityLayout(layout);
  return true;
}

QStringList LayoutSyncUseCase::authorityMeshComputerNames()
{
  const auto layout = deskflow::mesh::SettingsLayoutStore().currentLayout();
  if (!layout.has_value()) {
    return {};
  }
  const QString localName = Settings::value(Settings::Core::ComputerName).toString().trimmed();
  QStringList names;
  for (const auto &placement : layout->placements) {
    if (placement.kind != deskflow::mesh::ScreenPlacementKind::MeshComputer) {
      continue;
    }
    const QString name = placement.screenName.trimmed();
    if (name.isEmpty() || name.compare(localName, Qt::CaseInsensitive) == 0) {
      continue;
    }
    if (!names.contains(name, Qt::CaseInsensitive)) {
      names.append(name);
    }
  }
  return names;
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