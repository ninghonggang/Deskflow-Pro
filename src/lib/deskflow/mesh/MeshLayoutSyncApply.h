/*
 * Deskflow-Pro — apply mesh layout from wire with conflict policy
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/mesh/ILayoutStore.h"
#include "deskflow/mesh/MeshLayoutSyncPolicy.h"
#include "deskflow/mesh/ScreenLayout.h"

class QString;

namespace deskflow {
class IStream;
}

namespace deskflow::mesh {

struct LayoutWireApplyResult
{
  LayoutSyncDecision decision = LayoutSyncDecision::AlreadyAligned;
  ScreenLayout effectiveLayout;
  bool effectiveLayoutValid = false;
};

/** Merge incoming DLRV JSON with local store; optionally push LOFR when local wins (client stream). */
[[nodiscard]] LayoutWireApplyResult mergeIncomingLayoutJson(const QString &json, ILayoutStore &store,
                                                              deskflow::IStream *pushBackStream = nullptr);

void pushLayoutOffer(deskflow::IStream *stream, const ScreenLayout &layout);

} // namespace deskflow::mesh