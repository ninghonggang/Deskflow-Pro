/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "server/ServerClipboardHost.h"

#include "deskflow/Computer.h"
#include "server/BaseClientProxy.h"
#include "server/PrimaryClient.h"
#include "server/Server.h"

bool ServerClipboardHost::clipboardEnabled() const
{
  return m_server.m_enableClipboard;
}

size_t ServerClipboardHost::maximumClipboardSizeKb() const
{
  return m_server.m_maximumClipboardSize;
}

BaseClientProxy *ServerClipboardHost::primaryClientProxy()
{
  return m_server.m_primaryClient;
}

std::string ServerClipboardHost::primaryClientName() const
{
  return m_server.getName(m_server.m_primaryClient);
}

BaseClientProxy *ServerClipboardHost::activeClient()
{
  return m_server.m_active;
}

std::string ServerClipboardHost::clientName(const BaseClientProxy *client) const
{
  return m_server.getName(client);
}

bool ServerClipboardHost::clientFileClipboardSupported(const BaseClientProxy *client) const
{
  return client != nullptr && client->fileClipboardSupported();
}

bool ServerClipboardHost::knowsClient(const BaseClientProxy *client) const
{
  return client != nullptr && m_server.m_clientSet.contains(const_cast<BaseClientProxy *>(client));
}

BaseClientProxy *ServerClipboardHost::findClientByName(const std::string &name)
{
  const auto it = m_server.m_clients.find(name);
  if (it == m_server.m_clients.end()) {
    return nullptr;
  }
  return it->second;
}

bool ServerClipboardHost::fileClipPortSupportsPromise() const
{
  return m_server.m_computer != nullptr && m_server.m_computer->fileClipPortSupportsPromise();
}

deskflow::clipboard::IClipboardEchoPolicy &ServerClipboardHost::clipboardEchoPolicy()
{
  return m_server.clipboardEchoPolicy();
}

const deskflow::clipboard::IClipboardEchoPolicy &ServerClipboardHost::clipboardEchoPolicy() const
{
  return m_server.clipboardEchoPolicy();
}

IEventQueue *ServerClipboardHost::eventQueue()
{
  return m_server.m_events;
}