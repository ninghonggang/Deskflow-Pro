/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/ClipboardTypes.h"
#include "deskflow/clipboard/IClipboardHost.h"
#include "deskflow/clipboard/ServerClipboardLanes.h"

namespace deskflow::clipboard {

//! Owns per-clipboard slot state for `Server` (WP-4b aggregate).
class ServerClipboardSlotStore
{
public:
  ServerClipboardSlotEntity &slot(ClipboardID id);
  const ServerClipboardSlotEntity &slot(ClipboardID id) const;

  static ServerClipboardSlot asMutableView(ServerClipboardSlotEntity &entity);
  void clearFileOffer(ClipboardID id);

private:
  ServerClipboardSlotEntity m_slots[kClipboardEnd]{};
};

} // namespace deskflow::clipboard