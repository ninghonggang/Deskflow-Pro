/*
 * Deskflow-Pro
 */

#include "deskflow/mesh/PeerMonitorCatalogStore.h"

#include "common/Settings.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

namespace deskflow::mesh {

namespace {

QString settingsKey(const QString &peerScreenName)
{
  return QStringLiteral("pairing/peerMonitorCatalog_%1").arg(peerScreenName);
}

QJsonObject entryToJson(const ScreenCatalogEntry &e)
{
  QJsonObject o;
  o.insert(QStringLiteral("stableId"), e.stableId);
  o.insert(QStringLiteral("x"), e.x);
  o.insert(QStringLiteral("y"), e.y);
  o.insert(QStringLiteral("w"), e.w);
  o.insert(QStringLiteral("h"), e.h);
  o.insert(QStringLiteral("flags"), static_cast<int>(e.flags));
  return o;
}

ScreenCatalogEntry entryFromJson(const QJsonObject &o)
{
  ScreenCatalogEntry e;
  e.stableId = o.value(QStringLiteral("stableId")).toString();
  e.x = o.value(QStringLiteral("x")).toInt();
  e.y = o.value(QStringLiteral("y")).toInt();
  e.w = o.value(QStringLiteral("w")).toInt();
  e.h = o.value(QStringLiteral("h")).toInt();
  e.flags = static_cast<quint8>(o.value(QStringLiteral("flags")).toInt());
  return e;
}

} // namespace

void PeerMonitorCatalogStore::saveCatalogForPeer(const QString &peerScreenName,
                                                 const QVector<ScreenCatalogEntry> &catalog)
{
  if (peerScreenName.isEmpty() || catalog.isEmpty()) {
    return;
  }
  QJsonArray arr;
  for (const auto &e : catalog) {
    arr.append(entryToJson(e));
  }
  Settings::setValue(settingsKey(peerScreenName), QString::fromUtf8(QJsonDocument(arr).toJson(QJsonDocument::Compact)));
  Settings::save(false);
}

QVector<ScreenCatalogEntry> PeerMonitorCatalogStore::catalogForPeer(const QString &peerScreenName)
{
  const auto raw = Settings::value(settingsKey(peerScreenName)).toString();
  if (raw.isEmpty()) {
    return {};
  }
  const auto doc = QJsonDocument::fromJson(raw.toUtf8());
  if (!doc.isArray()) {
    return {};
  }
  QVector<ScreenCatalogEntry> out;
  for (const auto &v : doc.array()) {
    if (v.isObject()) {
      out.append(entryFromJson(v.toObject()));
    }
  }
  return out;
}

} // namespace deskflow::mesh