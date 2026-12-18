/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/mesh/MeshScreenCatalogHandshake.h"

#include "base/Log.h"
#include "common/MeshLayoutWireHooks.h"
#include "common/MeshWireHooks.h"
#include "deskflow/mesh/LayoutBroadcastService.h"
#include "deskflow/mesh/LayoutJsonCodec.h"
#include "deskflow/mesh/MeshLayoutSyncApply.h"
#include "deskflow/mesh/MeshPlanService.h"
#include "deskflow/mesh/SettingsLayoutStore.h"
#include "deskflow/ProtocolTypes.h"
#include "deskflow/mesh/IScreenIdentity.h"
#include "deskflow/mesh/ScreenCatalogCodec.h"
#include "io/IStream.h"
#include "platform/ScreenIdentityFactory.h"

#include <cstring>

namespace deskflow::mesh {

namespace {

void sendLocalCatalog(deskflow::IStream *stream)
{
  const auto identity = createScreenIdentity();
  if (!identity) {
    return;
  }
  const auto catalog = identity->localScreenCatalog();
  if (catalog.isEmpty()) {
    return;
  }
  ScreenCatalogCodec::writeCatalog(stream, catalog);
}

} // namespace

void registerMeshClientWireHooks()
{
  wire::setSendScreenCatalog(&sendLocalCatalog);

  wire::setApplyLayoutJson([](const QString &json, deskflow::IStream *replyStream) {
    const auto result = mergeIncomingLayoutJson(json, replyStream);
    if (result.effectiveLayoutValid) {
      LOG_INFO(
          "mesh layout: DLRV merge decision %u effective revision %llu",
          static_cast<unsigned>(result.decision),
          static_cast<unsigned long long>(result.effectiveLayout.revision)
      );
    }
  });

  wire::setRequestLayoutPull([](deskflow::IStream *stream) {
    if (!MeshPlanService::isMeshGroupConfigured()) {
      return;
    }
    LayoutBroadcastService::writeLayoutPull(stream, 0);
    LOG_DEBUG("mesh layout: sent LPUL");
  });
}

MeshCatalogConsumeResult tryConsumeClientScreenCatalog(deskflow::IStream *stream, int16_t clientMinor)
{
  MeshCatalogConsumeResult result;
  if (clientMinor < 9 || stream == nullptr) {
    return result;
  }
  if (!stream->isReady()) {
    return result;
  }

  QVector<ScreenCatalogEntry> catalog;
  if (!ScreenCatalogCodec::readCatalog(stream, catalog)) {
    return result;
  }

  result.consumed = true;
  result.hostStableId = hostStableIdFromCatalog(catalog);
  result.accepted = !result.hostStableId.isEmpty();
  ScreenCatalogCodec::writeAck(stream, result.accepted ? 1 : 0);
  return result;
}

} // namespace deskflow::mesh