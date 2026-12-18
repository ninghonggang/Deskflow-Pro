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
#include "deskflow/mesh/MeshAuthorityLayoutBuilder.h"
#include "deskflow/mesh/SettingsLayoutStore.h"
#include "platform/ScreenIdentityFactory.h"
#include "server/BaseClientProxy.h"

namespace deskflow::mesh {

namespace {

ScreenLayout authorityLayoutForPublish(const QString &peerScreenName)
{
  (void)peerScreenName;
  SettingsLayoutStore store;
  if (const auto cached = store.currentLayout(); cached.has_value() && cached->revision > 0 &&
                          !cached->placements.isEmpty()) {
    return *cached;
  }
  auto layout = buildAuthorityLayoutFromEnvironment(store.revision());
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