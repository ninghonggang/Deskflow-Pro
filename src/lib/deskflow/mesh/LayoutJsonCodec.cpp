/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/mesh/LayoutJsonCodec.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

namespace deskflow::mesh {

namespace {

ScreenLayout layoutFromJson(const QJsonObject &obj)
{
  ScreenLayout layout;
  layout.layoutId = obj.value(QStringLiteral("layoutId")).toString();
  layout.displayName = obj.value(QStringLiteral("displayName")).toString();
  layout.authorityStableId = obj.value(QStringLiteral("authorityStableId")).toString();
  layout.revision = static_cast<quint64>(obj.value(QStringLiteral("revision")).toDouble());
  layout.modifiedAtUtcMs = static_cast<quint64>(obj.value(QStringLiteral("modifiedAtUtcMs")).toDouble());
  layout.editSource = obj.value(QStringLiteral("editSource")).toInt() == 1 ? LayoutEditSource::Manual
                                                                          : LayoutEditSource::Default;

  const auto placements = obj.value(QStringLiteral("placements")).toArray();
  for (const auto &item : placements) {
    const auto p = item.toObject();
    ScreenPlacement placement;
    placement.stableId = p.value(QStringLiteral("stableId")).toString();
    placement.screenName = p.value(QStringLiteral("screenName")).toString();
    placement.isLocal = p.value(QStringLiteral("isLocal")).toBool();
    placement.kind = p.value(QStringLiteral("kind")).toInt() == 1 ? ScreenPlacementKind::DisplayTile
                                                                  : ScreenPlacementKind::MeshComputer;
    placement.hostComputerName = p.value(QStringLiteral("hostComputerName")).toString();
    placement.primaryAxis = p.value(QStringLiteral("primaryAxis")).toInt() == 1 ? ScreenPrimaryAxis::Vertical
                                                                               : ScreenPrimaryAxis::Horizontal;
    const auto rect = p.value(QStringLiteral("virtualRect")).toObject();
    placement.virtualRect = QRect(
        rect.value(QStringLiteral("x")).toInt(), rect.value(QStringLiteral("y")).toInt(),
        rect.value(QStringLiteral("w")).toInt(), rect.value(QStringLiteral("h")).toInt()
    );
    layout.placements.append(placement);
  }
  return layout;
}

QJsonObject layoutToJson(const ScreenLayout &layout)
{
  QJsonObject root;
  root.insert(QStringLiteral("layoutId"), layout.layoutId);
  root.insert(QStringLiteral("displayName"), layout.displayName);
  root.insert(QStringLiteral("authorityStableId"), layout.authorityStableId);
  root.insert(QStringLiteral("revision"), static_cast<double>(layout.revision));
  root.insert(QStringLiteral("modifiedAtUtcMs"), static_cast<double>(layout.modifiedAtUtcMs));
  root.insert(QStringLiteral("editSource"), static_cast<int>(layout.editSource));

  QJsonArray placements;
  for (const auto &p : layout.placements) {
    QJsonObject item;
    item.insert(QStringLiteral("stableId"), p.stableId);
    item.insert(QStringLiteral("screenName"), p.screenName);
    item.insert(QStringLiteral("isLocal"), p.isLocal);
    item.insert(QStringLiteral("kind"), static_cast<int>(p.kind));
    if (!p.hostComputerName.isEmpty()) {
      item.insert(QStringLiteral("hostComputerName"), p.hostComputerName);
    }
    item.insert(QStringLiteral("primaryAxis"), static_cast<int>(p.primaryAxis));
    QJsonObject rect;
    rect.insert(QStringLiteral("x"), p.virtualRect.x());
    rect.insert(QStringLiteral("y"), p.virtualRect.y());
    rect.insert(QStringLiteral("w"), p.virtualRect.width());
    rect.insert(QStringLiteral("h"), p.virtualRect.height());
    item.insert(QStringLiteral("virtualRect"), rect);
    placements.append(item);
  }
  root.insert(QStringLiteral("placements"), placements);
  return root;
}

} // namespace

QString LayoutJsonCodec::serialize(const ScreenLayout &layout)
{
  return QString::fromUtf8(QJsonDocument(layoutToJson(layout)).toJson(QJsonDocument::Compact));
}

std::optional<ScreenLayout> LayoutJsonCodec::parse(const QString &json)
{
  if (json.isEmpty()) {
    return std::nullopt;
  }
  const auto doc = QJsonDocument::fromJson(json.toUtf8());
  if (!doc.isObject()) {
    return std::nullopt;
  }
  return layoutFromJson(doc.object());
}

} // namespace deskflow::mesh