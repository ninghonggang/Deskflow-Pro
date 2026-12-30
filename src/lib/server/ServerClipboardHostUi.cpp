/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "server/ServerClipboardHost.h"

#include "deskflow/clipboard/IFileTransferUI.h"
#include "deskflow/ipc/IGuiCoreIpcPort.h"
#include "server/PrimaryClient.h"
#include "server/Server.h"

void ServerClipboardHost::sendIpc(const QString &tag, const QString &payload)
{
  deskflow::ipc::guiCoreIpcPort().sendIpcCommand(tag, payload);
}

void ServerClipboardHost::notifyClipboardFailed(const QString &peer, const char *direction, const char *reason)
{
  deskflow::clipboard::fileTransferUI().reportFailed(peer, QString::fromLatin1(direction), QString::fromLatin1(reason));
}

void ServerClipboardHost::sendClipboardProgress(const QString &phase, qint64 done, qint64 total, const QString &peer)
{
  deskflow::clipboard::fileTransferUI().reportProgress(phase, done, total, peer);
}

void ServerClipboardHost::syncClipboardsToActive()
{
  m_server.syncClipboards();
}

void ServerClipboardHost::syncFileOfferLanesToActive()
{
  m_server.syncFileOfferLanesToActive();
}

void ServerClipboardHost::resyncPrimaryClipboardAfterGrab(ClipboardID id, uint32_t seqNum)
{
  m_server.onClipboardChanged(m_server.m_primaryClient, id, seqNum);
}