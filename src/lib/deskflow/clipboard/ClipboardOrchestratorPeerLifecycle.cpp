/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/clipboard/ClipboardOrchestrator.h"

#include "deskflow/ClipboardTypes.h"

#include <QString>

namespace deskflow::clipboard {

void ClipboardOrchestrator::onPeerDisconnected(BaseClientProxy *client)
{
  if (!m_host.knowsClient(client)) {
    return;
  }
  const std::string name = m_host.clientName(client);
  const bool hadSender = m_host.hasActiveFileSender(client);
  m_host.stopFileSender(client, hadSender ? "disconnected" : nullptr);

  if (m_host.primaryReceiver() != nullptr && m_host.primaryReceiveState() != nullptr) {
    const ClipboardID receiveId = m_host.primaryReceiveClipboardId();
    if (receiveId < kClipboardEnd) {
      const ServerClipboardSlot slot = m_host.clipboardSlot(receiveId);
      if (slot.clipboardOwner == name) {
        m_host.notifyClipboardFailed(QString::fromStdString(name), "receiving", "disconnected");
        m_host.failPrimaryReceive();
      }
    }
  }

  for (ClipboardID id = 0; id < kClipboardEnd; ++id) {
    const ServerClipboardSlot slot = m_host.clipboardSlot(id);
    if (slot.fileOfferActive && slot.clipboardOwner == name) {
      m_host.resetFileOffer(id);
    }
  }
}

} // namespace deskflow::clipboard