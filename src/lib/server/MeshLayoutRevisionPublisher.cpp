/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "server/MeshLayoutRevisionPublisher.h"

#include "base/Log.h"
#include "common/Settings.h"
#include "deskflow/mesh/IScreenIdentity.h"
#include "deskflow/mesh/LayoutBroadcastService.h"
#include "deskflow/mesh/LayoutJsonCodec.h"
#include "deskflow/mesh/MeshLayoutAuthority.h"
#include "deskflow/mesh/SettingsLayoutStore.h"
#include "platform/ScreenIdentityFactory.h"
#include "server/BaseClientProxy.h"

namespace deskflow::mesh {

namespace {

ScreenLayout buildBootstrapLayout(const QString &peerScreenName)
{
  ScreenLayout layout;
  layout.layoutId = QStringLiteral("mesh-default");
  layout.displayName = QStringLiteral("Mesh group");
  layout.authorityStableId = localMeshHostStableId();
  layout.revision = SettingsLayoutStore().revision() + 1;

  const QString localName = Settings::value(Settings::Core::ComputerName).toString().trimmed();
  if (const auto identity = createScreenIdentity()) {
    const auto catalog = identity->localScreenCatalog();
    if (!catalog.isEmpty()) {
      ScreenPlacement localPlacement;
      localPlacement.screenName = localName;
      localPlacement.stableId = hostStableIdFromCatalog(catalog);
      localPlacement.isLocal = true;
      localPlacement.virtualRect = catalog.first().w > 0
          ? QRect(catalog.first().x, catalog.first().y, catalog.first().w, catalog.first().h)
          : QRect(0, 0, 1920, 1080);
      layout.placements.append(localPlacement);
    }
  }

  if (!peerScreenName.isEmpty()) {
    ScreenPlacement peerPlacement;
    peerPlacement.screenName = peerScreenName;
    peerPlacement.isLocal = false;
    peerPlacement.virtualRect = QRect(1920, 0, 1920, 1080);
    layout.placements.append(peerPlacement);
  }

  return layout;
}

ScreenLayout authorityLayoutForPublish(const QString &peerScreenName)
{
  SettingsLayoutStore store;
  if (const auto cached = store.currentLayout(); cached.has_value() && !cached->placements.isEmpty()) {
    return *cached;
  }
  auto layout = buildBootstrapLayout(peerScreenName);
  store.applyAuthorityLayout(layout);
  return layout;
}

void sendRevision(BaseClientProxy *client, ScreenLayout layout)
{
  const QString json = LayoutJsonCodec::serialize(layout);
  if (client == nullptr || client->getStream() == nullptr) {
    return;
  }
  LayoutBroadcastService::writeRevision(client->getStream(), layout, json);
  LOG_INFO("mesh layout: sent DLRV revision %llu to \"%s\"", static_cast<unsigned long long>(layout.revision),
           client->getName().c_str());
}

} // namespace

void publishLayoutRevisionIfAuthority(BaseClientProxy *client, const QString &peerScreenName)
{
  if (!isLocalLayoutAuthority() || client == nullptr) {
    return;
  }
  sendRevision(client, authorityLayoutForPublish(peerScreenName));
}

bool handleLayoutPullRequest(BaseClientProxy *client, const QString &peerScreenName, uint32_t requestedRevision)
{
  (void)requestedRevision;
  if (!isLocalLayoutAuthority() || client == nullptr) {
    return false;
  }
  sendRevision(client, authorityLayoutForPublish(peerScreenName));
  return true;
}

} // namespace deskflow::mesh