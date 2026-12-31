/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "server/ServerClipboardHost.h"

#include "deskflow/clipboard/ClipboardLaneSlotUpdate.h"
#include "server/BaseClientProxy.h"
#include "server/PrimaryClient.h"
#include "server/Server.h"

void ServerClipboardHost::markAllClipboardsDirtyExceptPrimary(ClipboardID id)
{
  for (const auto &[name, client] : m_server.m_clients) {
    client->setClipboardDirty(id, client != m_server.m_primaryClient);
  }
}

deskflow::clipboard::ServerClipboardSlot ServerClipboardHost::clipboardSlot(ClipboardID id)
{
  return deskflow::clipboard::ServerClipboardSlotStore::asMutableView(m_server.m_clipboardSlots.slot(id));
}

uint32_t ServerClipboardHost::bumpFileClipboardSeq(ClipboardID id)
{
  return deskflow::clipboard::bumpFileClipboardSeq(m_server.m_clipboardSlots.slot(id));
}

void ServerClipboardHost::applyEagerLanesFromClipboard(ClipboardID id, const Clipboard &source)
{
  deskflow::clipboard::applyEagerLanesFromClipboard(m_server.m_clipboardSlots.slot(id), source);
}

void ServerClipboardHost::propagateClipboardGrabOwnership(BaseClientProxy *grabber, ClipboardID id, uint32_t seqNum)
{
  for (const auto &[name, client] : m_server.m_clients) {
    Q_UNUSED(name);
    if (client == grabber) {
      client->setClipboardDirty(id, false);
    } else {
      client->grabClipboard(id, seqNum);
    }
  }
}

bool ServerClipboardHost::markPrimaryClipboardStaleIfGrabbedWhileInactive(BaseClientProxy *grabber)
{
  if (grabber == m_server.m_primaryClient && m_server.m_active != m_server.m_primaryClient) {
    m_server.m_primaryClipboardStale = true;
    return true;
  }
  return false;
}