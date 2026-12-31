/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "server/ClipboardDataListener.h"

#include "server/Server.h"

#include "arch/Arch.h"
#include "base/EventQueueTimer.h"
#include "base/EventTypes.h"
#include "base/IEventQueue.h"
#include "base/Log.h"
#include "deskflow/PacketStreamFilter.h"
#include "deskflow/clipboard/transport/ClipboardDataSession.h"
#include "net/IDataSocket.h"
#include "net/IListenSocket.h"
#include "net/ISocketFactory.h"
#include "net/SocketException.h"

#include <memory>

namespace {

void deferDestroyClipboardDataSession(
    IEventQueue *events, std::unique_ptr<deskflow::clipboard::transport::ClipboardDataSession> session
)
{
  if (!session || events == nullptr) {
    return;
  }
  auto held = std::make_shared<std::unique_ptr<deskflow::clipboard::transport::ClipboardDataSession>>(std::move(session));
  EventQueueTimer *timer = events->newOneShotTimer(0.0, nullptr);
  events->addHandler(EventTypes::Timer, timer, [events, timer, held](const auto &) mutable {
    events->removeHandler(EventTypes::Timer, timer);
    events->deleteTimer(timer);
    held->reset();
  });
}

} // namespace

ClipboardDataListener::ClipboardDataListener(
    const NetworkAddress &address, std::unique_ptr<ISocketFactory> socketFactory, IEventQueue *events,
    SecurityLevel securityLevel, Server *server
)
    : m_socketFactory(std::move(socketFactory)),
      m_events(events),
      m_securityLevel(securityLevel),
      m_address(address),
      m_server(server)
{
  start();
  LOG_INFO("clipboard data: listening on port %d", m_address.getPort());
}

ClipboardDataListener::~ClipboardDataListener()
{
  stop();
}

void ClipboardDataListener::start()
{
  m_listen = m_socketFactory->createListen(ARCH->getAddrFamily(m_address.getAddress()), m_securityLevel);
  m_events->addHandler(EventTypes::ListenSocketConnecting, m_listen, [this](const auto &) { handleConnecting(); });
  m_listen->bind(m_address);
}

void ClipboardDataListener::setServer(Server *server)
{
  m_server = server;
}

void ClipboardDataListener::stop()
{
  m_sessions.clear();
  for (IDataSocket *socket : m_clientSockets) {
    m_events->removeHandler(EventTypes::ClientListenerAccepted, socket->getEventTarget());
    m_events->removeHandler(EventTypes::ClientListenerDisconnectedOnAccept, socket->getEventTarget());
    delete socket;
  }
  m_clientSockets.clear();

  if (m_listen != nullptr) {
    m_events->removeHandler(EventTypes::ListenSocketConnecting, m_listen);
    delete m_listen;
    m_listen = nullptr;
  }
}

void ClipboardDataListener::handleConnecting()
{
  std::unique_ptr<IDataSocket> socket;
  try {
    socket = m_listen->accept();
  } catch (const std::exception &ex) {
    LOG_ERR("clipboard data: accept failed: %s", ex.what());
    return;
  }
  if (!socket) {
    return;
  }

  auto *raw = socket.release();
  m_clientSockets.insert(raw);

  m_events->addHandler(EventTypes::ClientListenerAccepted, raw->getEventTarget(), [this, raw](const auto &) {
    handleAccepted(raw);
  });
  m_events->addHandler(
      EventTypes::ClientListenerDisconnectedOnAccept, raw->getEventTarget(),
      [this, raw](const auto &) { removeSocket(raw); }
  );

  if (m_securityLevel == SecurityLevel::PlainText) {
    m_events->addEvent(Event(EventTypes::ClientListenerAccepted, raw->getEventTarget()));
  }
}

void ClipboardDataListener::handleAccepted(IDataSocket *socket)
{
  LOG_INFO("clipboard data: accepted connection");
  auto *stream = new PacketStreamFilter(m_events, socket, false);
  auto session = deskflow::clipboard::transport::ClipboardDataSession::adoptServer(stream, m_events, "<data-peer>");
  if (!session) {
    return;
  }
  if (m_server != nullptr) {
    session->setMaxReceiveBytes(m_server->getMaximumClipboardSizeBytes());
  }
  deskflow::clipboard::transport::ClipboardDataSession *raw = session.get();
  raw->setOnPeerIdentified([this, raw](const std::string &peerName) {
    if (m_server == nullptr || peerName.empty()) {
      return;
    }
    for (auto it = m_sessions.begin(); it != m_sessions.end(); ++it) {
      if (it->get() != raw) {
        continue;
      }
      std::unique_ptr<deskflow::clipboard::transport::ClipboardDataSession> pending = std::move(*it);
      m_sessions.erase(it);
      if (auto leftover = m_server->adoptClipboardDataSession(peerName, std::move(pending))) {
        deferDestroyClipboardDataSession(m_events, std::move(leftover));
      }
      return;
    }
  });
  m_sessions.push_back(std::move(session));
}

void ClipboardDataListener::removeSocket(IDataSocket *socket)
{
  m_clientSockets.erase(socket);
  delete socket;
}