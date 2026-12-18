/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "server/MeshLayoutRevisionPublisher.h"

#include "base/Log.h"
#include "common/adapters/SettingsLayoutStore.h"
#include "deskflow/mesh/LayoutBroadcastService.h"
#include "deskflow/mesh/LayoutJsonCodec.h"
#include "deskflow/MeshAuthorityLayoutBuildService.h"
#include "deskflow/mesh/MeshInfrastructureServices.h"
#include "deskflow/mesh/MeshLayoutSyncApply.h"
#include "deskflow/mesh/MeshLayoutSyncPolicy.h"
#include "server/BaseClientProxy.h"

#include <QDateTime>

namespace deskflow::mesh {

namespace {

ScreenLayout localLayoutForWire()
{
  deskflow::common::adapters::SettingsLayoutStore store;
  if (const auto cached = store.currentLayout(); cached.has_value() && cached->revision > 0 &&
                          !cached->placements.isEmpty()) {
    return normalizeWinner(*cached);
  }
  auto layout = buildAuthorityLayoutFromSettings(store.revision());
  layout.editSource = LayoutEditSource::Default;
  if (layout.modifiedAtUtcMs == 0) {
    layout.modifiedAtUtcMs = static_cast<quint64>(QDateTime::currentMSecsSinceEpoch());
  }
  store.applyAuthorityLayout(layout);
  return layout;
}

void sendRevision(BaseClientProxy *client, const ScreenLayout &layout)
{
  const QString json = LayoutJsonCodec::serialize(layout);
  if (client == nullptr || client->getStream() == nullptr) {
    return;
  }
  LayoutBroadcastService::writeRevision(client->getStream(), layout, json);
  LOG_INFO("mesh layout: sent DLRV revision %llu to \"%s\" (%s)", static_cast<unsigned long long>(layout.revision),
           client->getName().c_str(), layout.editSource == LayoutEditSource::Manual ? "manual" : "default");
}

} // namespace

void publishLayoutRevisionToPeer(BaseClientProxy *client, const QString &peerScreenName)
{
  (void)peerScreenName;
  if (client == nullptr) {
    return;
  }
  sendRevision(client, localLayoutForWire());
}

void publishLayoutRevisionIfAuthority(BaseClientProxy *client, const QString &peerScreenName)
{
  publishLayoutRevisionToPeer(client, peerScreenName);
}

bool handleLayoutPullRequest(BaseClientProxy *client, const QString &peerScreenName, uint32_t requestedRevision)
{
  (void)requestedRevision;
  if (client == nullptr) {
    return false;
  }
  sendRevision(client, localLayoutForWire());
  (void)peerScreenName;
  return true;
}

bool handleLayoutOfferFromClient(BaseClientProxy *client, const QString &peerScreenName, const QString &json)
{
  (void)peerScreenName;
  if (client == nullptr) {
    return false;
  }
  auto *store = layoutStore();
  if (store == nullptr) {
    return false;
  }
  const auto merge = mergeIncomingLayoutJson(json, *store, nullptr);
  if (!merge.effectiveLayoutValid) {
    return false;
  }
  sendRevision(client, merge.effectiveLayout);
  return true;
}

} // namespace deskflow::mesh