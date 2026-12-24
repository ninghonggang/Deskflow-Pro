/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 *
 * Phase 1.3: composite of role ports — do not add fat virtual APIs here.
 */

#pragma once

#include "deskflow/clipboard/IClipboardPeerView.h"
#include "deskflow/clipboard/IClipboardPolicyView.h"
#include "deskflow/clipboard/IClipboardSlotStore.h"
#include "deskflow/clipboard/IClipboardUiPort.h"
#include "deskflow/clipboard/IPeerClipboardTransport.h"
#include "deskflow/clipboard/IPrimaryClipboardPort.h"
#include "deskflow/clipboard/IPrimaryTransferPort.h"
#include "deskflow/clipboard/ServerClipboardSlotView.h"

namespace deskflow::clipboard {

//! Server adapter implements all role ports; orchestrator depends on this composite.
class IClipboardHost : public IClipboardSlotStore,
                       public IClipboardPolicyView,
                       public IClipboardPeerView,
                       public IClipboardUiPort,
                       public IPrimaryClipboardPort,
                       public IPeerClipboardTransport,
                       public IPrimaryTransferPort
{
public:
  ~IClipboardHost() override = default;
};

} // namespace deskflow::clipboard