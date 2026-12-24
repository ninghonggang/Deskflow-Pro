/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "server/ServerClipboardHost.h"

#include "base/Event.h"
#include "base/EventTypes.h"
#include "deskflow/Computer.h"
#include "deskflow/FileClip.h"
#include "deskflow/FileClipboard.h"
#include "io/IStream.h"
#include "deskflow/ipc/CoreIpc.h"
#include "deskflow/ipc/MeshOutboundFileRelay.h"
#include "server/BaseClientProxy.h"
#include "server/PrimaryClient.h"
#include "deskflow/clipboard/ClipboardLaneSlotUpdate.h"
#include "server/Server.h"

ServerClipboardHost::ServerClipboardHost(Server &server) : m_server(server)
{
}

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

void ServerClipboardHost::sendIpc(const QString &tag, const QString &payload)
{
  ipcSendToClient(tag, payload);
}

void ServerClipboardHost::notifyClipboardFailed(const QString &peer, const char *direction, const char *reason)
{
  ipcSendToClient(
      QStringLiteral("clipboardFailed"),
      QStringLiteral("%1,%2,%3")
          .arg(peer, QString::fromLatin1(direction), QString::fromLatin1(reason))
  );
}

void ServerClipboardHost::sendClipboardProgress(const QString &phase, qint64 done, qint64 total, const QString &peer)
{
  ipcSendClipboardProgress(phase, done, total, peer);
}

void ServerClipboardHost::syncClipboardsToActive()
{
  m_server.syncClipboards();
}

void ServerClipboardHost::resyncPrimaryClipboardAfterGrab(ClipboardID id, uint32_t seqNum)
{
  m_server.onClipboardChanged(m_server.m_primaryClient, id, seqNum);
}

void ServerClipboardHost::propagateClipboardGrabOwnership(BaseClientProxy *grabber, ClipboardID id)
{
  for (const auto &[name, client] : m_server.m_clients) {
    Q_UNUSED(name);
    if (client == grabber) {
      client->setClipboardDirty(id, false);
    } else {
      client->grabClipboard(id);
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

bool ServerClipboardHost::fileClipPortSupportsPromise() const
{
  return m_server.m_computer != nullptr && m_server.m_computer->fileClipPortSupportsPromise();
}


IEventQueue *ServerClipboardHost::eventQueue()
{
  return m_server.m_events;
}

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