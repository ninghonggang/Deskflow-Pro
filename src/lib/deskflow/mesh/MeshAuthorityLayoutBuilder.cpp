/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/mesh/MeshAuthorityLayoutBuilder.h"

#include "common/Settings.h"
#include "deskflow/mesh/IScreenIdentity.h"
#include "deskflow/mesh/MeshGroupRegistryBuilder.h"
#include "deskflow/mesh/MeshLayoutAuthority.h"
#include "deskflow/mesh/PeerMonitorCatalogStore.h"
#include "deskflow/mesh/SettingsLayoutStore.h"
#include "platform/ScreenIdentityFactory.h"

#include <algorithm>

#include <QDateTime>

namespace deskflow::mesh {

namespace {

ScreenPlacement displayPlacement(const QString &hostComputer, const ScreenCatalogEntry &entry, bool isLocal,
                                 const IScreenIdentity *identity)
{
  ScreenPlacement p;
  p.kind = ScreenPlacementKind::DisplayTile;
  p.hostComputerName = hostComputer;
  p.stableId = entry.stableId;
  QString label;
  if (identity != nullptr && !entry.stableId.isEmpty()) {
    label = identity->screenNameForStableId(entry.stableId);
  }
  if (label.isEmpty()) {
    label = entry.stableId.isEmpty() ? QStringLiteral("%1-monitor").arg(hostComputer) : entry.stableId;
  }
  p.screenName = label;
  p.virtualRect = QRect(entry.x, entry.y, entry.w, entry.h);
  p.isLocal = isLocal;
  return p;
}

ScreenPlacement computerAnchor(const QString &screenName, bool isLocal, const QRect &rect)
{
  ScreenPlacement p;
  p.kind = ScreenPlacementKind::MeshComputer;
  p.screenName = screenName;
  p.hostComputerName = screenName;
  p.virtualRect = rect;
  p.isLocal = isLocal;
  return p;
}

QRect boundsOf(const QVector<ScreenPlacement> &tiles)
{
  QRect bounds;
  for (const auto &t : tiles) {
    if (t.virtualRect.isValid()) {
      bounds = bounds.isValid() ? bounds.united(t.virtualRect) : t.virtualRect;
    }
  }
  if (!bounds.isValid()) {
    return QRect(0, 0, 1920, 1080);
  }
  return bounds;
}

void appendGroup(ScreenLayout &layout, QVector<ScreenPlacement> tiles, int offsetX)
{
  if (tiles.isEmpty()) {
    return;
  }
  const QRect groupBounds = boundsOf(tiles);
  const int dx = offsetX - groupBounds.left();
  for (auto &tile : tiles) {
    if (tile.kind == ScreenPlacementKind::DisplayTile) {
      tile.virtualRect.translate(dx, 0);
    }
    layout.placements.append(tile);
  }
}

} // namespace

ScreenLayout buildAuthorityLayoutFromEnvironment(quint64 revisionBumpFromStore)
{
  ScreenLayout layout;
  layout.layoutId = QStringLiteral("mesh-default");
  layout.displayName = QStringLiteral("Mesh group");
  layout.authorityStableId = localMeshHostStableId();
  const auto storeRevision = SettingsLayoutStore().revision();
  layout.revision = std::max(storeRevision, revisionBumpFromStore) + 1;
  layout.editSource = LayoutEditSource::Default;
  layout.modifiedAtUtcMs = static_cast<quint64>(QDateTime::currentMSecsSinceEpoch());

  const QString localName = Settings::value(Settings::Core::ComputerName).toString().trimmed();
  const auto identity = createScreenIdentity();
  IScreenIdentity *identityRaw = identity.get();
  QVector<ScreenPlacement> localTiles;
  if (identityRaw != nullptr) {
    for (const auto &entry : identityRaw->localScreenCatalog()) {
      if (entry.w > 0 && entry.h > 0) {
        localTiles.append(displayPlacement(localName, entry, true, identityRaw));
      }
    }
  }
  if (!localName.isEmpty()) {
    localTiles.append(computerAnchor(localName, true, boundsOf(localTiles)));
  }

  int offsetX = 0;
  appendGroup(layout, localTiles, offsetX);
  offsetX = boundsOf(layout.placements).right() + 64;

  const auto registry = MeshGroupRegistryBuilder::buildFromSettings();
  for (const auto &peer : registry.groupPeers()) {
    if (peer.screenName.compare(localName, Qt::CaseInsensitive) == 0) {
      continue;
    }
    QVector<ScreenPlacement> peerTiles;
    const auto peerCatalog = PeerMonitorCatalogStore::catalogForPeer(peer.screenName);
    if (!peerCatalog.isEmpty()) {
      for (const auto &entry : peerCatalog) {
        if (entry.w > 0 && entry.h > 0) {
          peerTiles.append(displayPlacement(peer.screenName, entry, false, identityRaw));
        }
      }
    }
    peerTiles.append(computerAnchor(peer.screenName, false,
                                   peerTiles.isEmpty() ? QRect(0, 0, 1920, 1080) : boundsOf(peerTiles)));
    appendGroup(layout, peerTiles, offsetX);
    offsetX = boundsOf(layout.placements).right() + 64;
  }

  return layout;
}

} // namespace deskflow::mesh