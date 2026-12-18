/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/mesh/MeshLayoutSyncApply.h"

#include "base/Log.h"
#include "deskflow/mesh/LayoutBroadcastService.h"
#include "deskflow/mesh/LayoutJsonCodec.h"
#include "deskflow/mesh/MeshLayoutSyncPolicy.h"
#include "deskflow/mesh/SettingsLayoutStore.h"
#include "io/IStream.h"

namespace deskflow::mesh {

void pushLayoutOffer(deskflow::IStream *stream, const ScreenLayout &layout)
{
  if (stream == nullptr) {
    return;
  }
  const QString json = LayoutJsonCodec::serialize(layout);
  LayoutBroadcastService::writeLayoutOffer(stream, json);
  LOG_INFO("mesh layout: sent LOFR revision %llu (%s)", static_cast<unsigned long long>(layout.revision),
           layout.editSource == LayoutEditSource::Manual ? "manual" : "default");
}

LayoutWireApplyResult mergeIncomingLayoutJson(const QString &json, deskflow::IStream *pushBackStream)
{
  LayoutWireApplyResult result;
  const auto incomingOpt = LayoutJsonCodec::parse(json);
  if (!incomingOpt.has_value()) {
    return result;
  }
  ScreenLayout incoming = normalizeWinner(*incomingOpt);

  SettingsLayoutStore store;
  const auto localOpt = store.currentLayout();
  result.decision = decideLayoutSync(localOpt, incoming);

  if (result.decision == LayoutSyncDecision::AcceptIncoming) {
    store.applyAuthorityLayout(incoming);
    result.effectiveLayout = incoming;
    result.effectiveLayoutValid = true;
    LOG_INFO(
        "mesh layout: accepted peer layout revision %llu source=%s modifiedAt=%llu",
        static_cast<unsigned long long>(incoming.revision),
        incoming.editSource == LayoutEditSource::Manual ? "manual" : "default",
        static_cast<unsigned long long>(incoming.modifiedAtUtcMs)
    );
    return result;
  }

  if (result.decision == LayoutSyncDecision::KeepLocal && localOpt.has_value()) {
    result.effectiveLayout = normalizeWinner(*localOpt);
    result.effectiveLayoutValid = true;
    pushLayoutOffer(pushBackStream, result.effectiveLayout);
    LOG_INFO(
        "mesh layout: kept local revision %llu over peer %llu (local %s)",
        static_cast<unsigned long long>(result.effectiveLayout.revision),
        static_cast<unsigned long long>(incoming.revision),
        result.effectiveLayout.editSource == LayoutEditSource::Manual ? "manual" : "default"
    );
    return result;
  }

  if (localOpt.has_value()) {
    result.effectiveLayout = normalizeWinner(*localOpt);
    result.effectiveLayoutValid = true;
  } else {
    result.effectiveLayout = incoming;
    result.effectiveLayoutValid = true;
  }
  return result;
}

} // namespace deskflow::mesh