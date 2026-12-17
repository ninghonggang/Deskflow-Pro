/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "OSXScreenIdentity.h"

#include <CoreGraphics/CoreGraphics.h>

namespace deskflow::mesh {

namespace {

QString stableIdForDisplay(CGDirectDisplayID displayId)
{
  const uint32_t vendor = CGDisplayVendorNumber(displayId);
  const uint32_t model = CGDisplayModelNumber(displayId);
  const uint32_t serial = CGDisplaySerialNumber(displayId);
  if (vendor != 0 || model != 0 || serial != 0) {
    return QStringLiteral("mac-display-%1-%2-%3")
        .arg(vendor, 4, 16, QLatin1Char('0'))
        .arg(model, 4, 16, QLatin1Char('0'))
        .arg(serial, 8, 16, QLatin1Char('0'));
  }
  return QStringLiteral("mac-cg-display-%1").arg(displayId);
}

QVector<ScreenCatalogEntry> enumerateCatalog()
{
  QVector<ScreenCatalogEntry> catalog;
  CGDisplayCount displayCount = 0;
  if (CGGetActiveDisplayList(0, nullptr, &displayCount) != kCGErrorSuccess || displayCount == 0) {
    return catalog;
  }
  QVector<CGDirectDisplayID> displays(static_cast<int>(displayCount));
  if (CGGetActiveDisplayList(displayCount, displays.data(), &displayCount) != kCGErrorSuccess) {
    return {};
  }
  const CGDirectDisplayID mainId = CGMainDisplayID();
  catalog.reserve(static_cast<int>(displayCount));
  for (CGDisplayCount i = 0; i < displayCount; ++i) {
    const CGDirectDisplayID id = displays.at(static_cast<int>(i));
    const CGRect bounds = CGDisplayBounds(id);
    ScreenCatalogEntry entry;
    entry.stableId = stableIdForDisplay(id);
    entry.x = static_cast<qint32>(bounds.origin.x);
    entry.y = static_cast<qint32>(bounds.origin.y);
    entry.w = static_cast<qint32>(bounds.size.width);
    entry.h = static_cast<qint32>(bounds.size.height);
    if (id == mainId) {
      entry.flags |= ScreenCatalogPrimary;
    }
    catalog.append(entry);
  }
  return catalog;
}

} // namespace

QVector<QString> OSXScreenIdentity::localScreenStableIds() const
{
  QVector<QString> ids;
  for (const auto &entry : localScreenCatalog()) {
    ids.append(entry.stableId);
  }
  return ids;
}

QString OSXScreenIdentity::screenNameForStableId(const QString &stableId) const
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

QRect OSXScreenIdentity::virtualGeometryForStableId(const QString &stableId) const
{
  for (const auto &entry : localScreenCatalog()) {
    if (entry.stableId == stableId) {
      return QRect(entry.x, entry.y, entry.w, entry.h);
    }
  }
  return {};
}

QVector<ScreenCatalogEntry> OSXScreenIdentity::localScreenCatalog() const
{
  return enumerateCatalog();
}

} // namespace deskflow::mesh