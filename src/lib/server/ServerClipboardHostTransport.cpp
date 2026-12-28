/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "server/ServerClipboardHost.h"

#include "io/IStream.h"
#include "server/BaseClientProxy.h"
#include "server/PrimaryClient.h"
#include "server/Server.h"

bool ServerClipboardHost::primaryGetClipboard(ClipboardID id, Clipboard *out)
{
  return m_server.m_primaryClient->getClipboard(id, out);
}

bool ServerClipboardHost::primaryGetClipboardFilePaths(ClipboardID id, std::vector<std::string> &paths)
{
  return m_server.m_primaryClient->getClipboardFilePaths(id, paths);
}

bool ServerClipboardHost::peerGetClipboard(const BaseClientProxy *peer, ClipboardID id, Clipboard *out)
{
  return peer != nullptr && peer->getClipboard(id, out);
}

void ServerClipboardHost::markClipboardDirtyExceptSender(const BaseClientProxy *sender, ClipboardID id)
{
  for (const auto &[name, client] : m_server.m_clients) {
    Q_UNUSED(name);
    client->setClipboardDirty(id, client != sender);
  }
}

void ServerClipboardHost::primaryMirrorClipboard(ClipboardID id, const Clipboard &data)
{
  m_server.m_primaryClient->setClipboard(id, const_cast<Clipboard *>(&data));
}

void ServerClipboardHost::peerSetClipboard(BaseClientProxy *peer, ClipboardID id, Clipboard *data)
{
  peer->setClipboard(id, data);
}

void ServerClipboardHost::peerSendFileClipboardOffer(
    BaseClientProxy *peer, ClipboardID id, uint32_t seq, const std::string &descriptor
)
{
  peer->sendFileClipboardOffer(id, seq, descriptor);
}

void ServerClipboardHost::peerSendFileClipboardCancel(
    BaseClientProxy *peer, ClipboardID id, uint32_t seq, uint8_t reasonByte
)
{
  peer->sendFileClipboardCancel(id, seq, reasonByte);
}

deskflow::IStream *ServerClipboardHost::peerStream(BaseClientProxy *peer)
{
  return peer->getStream();
}