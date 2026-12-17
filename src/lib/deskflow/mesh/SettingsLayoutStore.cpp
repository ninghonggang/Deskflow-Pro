/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/mesh/SettingsLayoutStore.h"

#include "common/Settings.h"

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

  const auto placements = obj.value(QStringLiteral("placements")).toArray();
  for (const auto &item : placements) {
    const auto p = item.toObject();
    ScreenPlacement placement;
    placement.stableId = p.value(QStringLiteral("stableId")).toString();
    placement.screenName = p.value(QStringLiteral("screenName")).toString();
    placement.isLocal = p.value(QStringLiteral("isLocal")).toBool();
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

  QJsonArray placements;
  for (const auto &p : layout.placements) {
    QJsonObject item;
    item.insert(QStringLiteral("stableId"), p.stableId);
    item.insert(QStringLiteral("screenName"), p.screenName);
    item.insert(QStringLiteral("isLocal"), p.isLocal);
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

std::optional<ScreenLayout> SettingsLayoutStore::currentLayout() const
{
  const auto raw = Settings::value(Settings::Pairing::MeshAuthorityLayoutJson).toString();
  if (raw.isEmpty()) {
    return std::nullopt;
  }
  const auto doc = QJsonDocument::fromJson(raw.toUtf8());
  if (!doc.isObject()) {
    return std::nullopt;
  }
  return layoutFromJson(doc.object());
}

quint64 SettingsLayoutStore::revision() const
{
  return static_cast<quint64>(Settings::value(Settings::Pairing::MeshLayoutRevision).toULongLong());
}

void SettingsLayoutStore::applyAuthorityLayout(const ScreenLayout &layout)
{
  const auto json = QString::fromUtf8(QJsonDocument(layoutToJson(layout)).toJson(QJsonDocument::Compact));
  Settings::setValue(Settings::Pairing::MeshAuthorityLayoutJson, json);
  Settings::setValue(Settings::Pairing::MeshLayoutRevision, QString::number(layout.revision));
}

void SettingsLayoutStore::clear()
{
  Settings::setValue(Settings::Pairing::MeshAuthorityLayoutJson, QString());
  Settings::setValue(Settings::Pairing::MeshLayoutRevision, QStringLiteral("0"));
}

} // namespace deskflow::mesh