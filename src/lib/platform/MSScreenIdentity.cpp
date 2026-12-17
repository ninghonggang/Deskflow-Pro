/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "MSScreenIdentity.h"

#include <windows.h>

#include <QRect>

namespace deskflow::mesh {

namespace {

QString normalizeDeviceId(QString deviceId)
{
  deviceId = deviceId.trimmed().toLower();
  return deviceId.replace(QLatin1Char('\\'), QLatin1Char('#'));
}

struct MonitorCollectContext
{
  QVector<ScreenCatalogEntry> *catalog = nullptr;
};

BOOL CALLBACK collectMonitor(HMONITOR monitor, HDC, LPRECT, LPARAM param)
{
  auto *ctx = reinterpret_cast<MonitorCollectContext *>(param);
  if (!ctx || !ctx->catalog) {
    return TRUE;
  }
  MONITORINFOEXW info = {};
  info.cbSize = sizeof(info);
  if (!GetMonitorInfoW(monitor, &info)) {
    return TRUE;
  }
  DISPLAY_DEVICEW device = {};
  device.cbSize = sizeof(device);
  if (!EnumDisplayDevicesW(info.szDevice, 0, &device, 0)) {
    return TRUE;
  }
  ScreenCatalogEntry entry;
  entry.stableId = normalizeDeviceId(QString::fromWCharArray(device.DeviceID));
  if (entry.stableId.isEmpty()) {
    entry.stableId = QStringLiteral("win-monitor-%1").arg(ctx->catalog->size());
  }
  entry.x = info.rcMonitor.left;
  entry.y = info.rcMonitor.top;
  entry.w = info.rcMonitor.right - info.rcMonitor.left;
  entry.h = info.rcMonitor.bottom - info.rcMonitor.top;
  if (info.dwFlags & MONITORINFOF_PRIMARY) {
    entry.flags |= ScreenCatalogPrimary;
  }
  ctx->catalog->append(entry);
  return TRUE;
}

QVector<ScreenCatalogEntry> enumerateCatalog()
{
  QVector<ScreenCatalogEntry> catalog;
  MonitorCollectContext ctx{&catalog};
  EnumDisplayMonitors(nullptr, nullptr, collectMonitor, reinterpret_cast<LPARAM>(&ctx));
  return catalog;
}

} // namespace

QVector<QString> MSScreenIdentity::localScreenStableIds() const
{
  QVector<QString> ids;
  for (const auto &entry : localScreenCatalog()) {
    ids.append(entry.stableId);
  }
  return ids;
}

QString MSScreenIdentity::screenNameForStableId(const QString &stableId) const
{
  int index = 0;
  for (const auto &entry : localScreenCatalog()) {
    if (entry.stableId == stableId) {
      return QStringLiteral("display-%1").arg(index);
    }
    ++index;
  }
  return {};
}

QRect MSScreenIdentity::virtualGeometryForStableId(const QString &stableId) const
{
  for (const auto &entry : localScreenCatalog()) {
    if (entry.stableId == stableId) {
      return QRect(entry.x, entry.y, entry.w, entry.h);
    }
  }
  return {};
}

QVector<ScreenCatalogEntry> MSScreenIdentity::localScreenCatalog() const
{
  return enumerateCatalog();
}

} // namespace deskflow::mesh