/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "server/ServerClipboardHost.h"

#include "base/Event.h"
#include "base/EventTypes.h"
#include "deskflow/FileClip.h"
#include "deskflow/FileClipboard.h"
#include "deskflow/ipc/MeshOutboundFileRelay.h"
#include "server/BaseClientProxy.h"
#include "server/PrimaryClient.h"
#include "server/Server.h"

void ServerClipboardHost::failPrimaryReceive()
{
  m_server.m_clipboardOrchestrator.primaryTransfer().failPrimaryReceive();
}

void ServerClipboardHost::stopAllFileSenders(const char *failToken)
{
  m_server.m_clipboardOrchestrator.primaryTransfer().stopAllFileSenders(failToken);
}

void ServerClipboardHost::stopFileSender(BaseClientProxy *client, const char *failToken)
{
  m_server.m_clipboardOrchestrator.primaryTransfer().stopFileSender(client, failToken);
}

bool ServerClipboardHost::hasActiveFileSender(const BaseClientProxy *client) const
{
  return m_server.m_clipboardOrchestrator.primaryTransfer().hasActiveFileSender(client);
}

void ServerClipboardHost::resetFileOffer(ClipboardID id)
{
  m_server.m_clipboardOrchestrator.primaryTransfer().resetFileOffer(id);
}

deskflow::fileclip::Receiver *ServerClipboardHost::primaryReceiver()
{
  return m_server.m_clipboardOrchestrator.primaryTransfer().primaryReceiver();
}

void ServerClipboardHost::setPrimaryReceiver(std::unique_ptr<deskflow::fileclip::Receiver> receiver)
{
  m_server.m_clipboardOrchestrator.primaryTransfer().setPrimaryReceiver(std::move(receiver));
}

void ServerClipboardHost::abortAndClearPrimaryReceiver()
{
  m_server.m_clipboardOrchestrator.primaryTransfer().abortAndClearPrimaryReceiver();
}

ClipboardID ServerClipboardHost::primaryReceiveClipboardId() const
{
  return m_server.m_clipboardOrchestrator.primaryTransfer().primaryReceiveClipboardId();
}

uint32_t ServerClipboardHost::primaryReceiveSeq() const
{
  return m_server.m_clipboardOrchestrator.primaryTransfer().primaryReceiveSeq();
}

void ServerClipboardHost::setPrimaryReceiveContext(
    ClipboardID id, uint32_t seq, std::shared_ptr<deskflow::clipboard::ClipboardFileFetchState> state
)
{
  m_server.m_clipboardOrchestrator.primaryTransfer().setPrimaryReceiveContext(id, seq, std::move(state));
}

std::shared_ptr<deskflow::clipboard::ClipboardFileFetchState> ServerClipboardHost::primaryReceiveState()
{
  return m_server.m_clipboardOrchestrator.primaryTransfer().primaryReceiveState();
}

void ServerClipboardHost::clearPrimaryReceiveState()
{
  m_server.m_clipboardOrchestrator.primaryTransfer().clearPrimaryReceiveState();
}

void ServerClipboardHost::startPrimaryReceiveWatchdog()
{
  m_server.m_clipboardOrchestrator.primaryTransfer().startPrimaryReceiveWatchdog();
}

void ServerClipboardHost::stopPrimaryReceiveWatchdog()
{
  m_server.m_clipboardOrchestrator.primaryTransfer().stopPrimaryReceiveWatchdog();
}

void ServerClipboardHost::setPrimaryPromiseContext(ClipboardID id, uint32_t seq)
{
  m_server.m_clipboardOrchestrator.primaryTransfer().setPrimaryPromiseContext(id, seq);
}

void ServerClipboardHost::clearPrimaryPromiseContext(ClipboardID id)
{
  m_server.m_clipboardOrchestrator.primaryTransfer().clearPrimaryPromiseContext(id);
}

std::pair<ClipboardID, uint32_t> ServerClipboardHost::primaryPromiseContext() const
{
  return m_server.m_clipboardOrchestrator.primaryTransfer().primaryPromiseContext();
}

std::mutex &ServerClipboardHost::primaryFetchMutex()
{
  return m_server.m_clipboardOrchestrator.primaryTransfer().primaryFetchMutex();
}

std::shared_ptr<deskflow::clipboard::ClipboardFileFetchState> ServerClipboardHost::primaryFetchState()
{
  return m_server.m_clipboardOrchestrator.primaryTransfer().primaryFetchState();
}

void ServerClipboardHost::setPrimaryFetchState(std::shared_ptr<deskflow::clipboard::ClipboardFileFetchState> state)
{
  m_server.m_clipboardOrchestrator.primaryTransfer().setPrimaryFetchState(std::move(state));
}

void ServerClipboardHost::postFileFetchEvent(deskflow::clipboard::ClipboardFileFetchEventData *request)
{
  m_server.m_events->addEvent(Event(EventTypes::ServerFileFetchRequest, &m_server, request));
}

void ServerClipboardHost::postFileFetchComplete(deskflow::clipboard::ClipboardFileFetchCompleteData *data)
{
  m_server.m_events->addEvent(Event(EventTypes::ServerFileFetchComplete, &m_server, data));
}

bool ServerClipboardHost::setPrimaryFilePromise(
    const std::vector<std::string> &names, std::shared_ptr<deskflow::clipboard::IFilePromiseProvider> provider
)
{
  return m_server.m_primaryClient->setFilePromise(names, std::move(provider));
}

void ServerClipboardHost::clearPrimaryFilePromise()
{
  m_server.m_primaryClient->clearFilePromise();
}

void ServerClipboardHost::storeFileSender(BaseClientProxy *client, std::unique_ptr<deskflow::fileclip::Sender> sender)
{
  m_server.m_clipboardOrchestrator.primaryTransfer().storeFileSender(client, std::move(sender));
}

void ServerClipboardHost::requestFileClipboardFetch(BaseClientProxy *owner, ClipboardID id, uint32_t seq)
{
  owner->sendFileClipboardFetch(id, seq);
}

std::vector<std::string> ServerClipboardHost::fetchMeshOutboundRelayedFilePaths(
    ClipboardID id, uint32_t seq, int itemIndex
)
{
  return ipcMeshOutboundFilePasteFetch(id, seq, itemIndex);
}

void ServerClipboardHost::sendFileClipboardCancelToOwner(
    BaseClientProxy *owner, ClipboardID id, uint32_t seq, uint8_t reasonByte
)
{
  owner->sendFileClipboardCancel(id, seq, reasonByte);
}