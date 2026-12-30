/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2025 Deskflow Developers
 * SPDX-FileCopyrightText: (C) 2012 - 2016 Synergy App Ltd
 * SPDX-FileCopyrightText: (C) 2004 Chris Schoeneman
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "server/ClientProxyUnknown.h"

#include "base/IEventQueue.h"
#include "base/Log.h"
#include "deskflow/DeskflowException.h"
#include "deskflow/ProtocolTypes.h"
#include "deskflow/ProtocolUtil.h"
#include "deskflow/connection/IPeerHandshake.h"
#include "deskflow/connection/PeerHandshakeTypes.h"
#include "io/IStream.h"
#include "server/ClientProxy1_0.h"
#include "server/ClientProxy1_1.h"
#include "server/ClientProxy1_2.h"
#include "server/ClientProxy1_3.h"
#include "server/ClientProxy1_4.h"
#include "server/ClientProxy1_5.h"
#include "server/ClientProxy1_6.h"
#include "server/ClientProxy1_7.h"
#include "server/ClientProxy1_8.h"
#include "server/ClientProxy1_9.h"
#include "server/Server.h"

#include "common/Settings.h"
#include "deskflow/clipboard/transport/ClipboardDataPortCodec.h"

//
// ClientProxyUnknown
//

ClientProxyUnknown::ClientProxyUnknown(deskflow::IStream *stream, double timeout, Server *server, IEventQueue *events)
    : m_stream(stream),
      m_server(server),
      m_events(events)
{
  assert(m_server != nullptr);

  m_events->addHandler(EventTypes::Timer, this, [this](const auto &) { handleTimeout(); });
  m_timer = m_events->newOneShotTimer(timeout, this);
  addStreamHandlers();
  scheduleBarrierHello();
}

void ClientProxyUnknown::sendBarrierHello()
{
  const auto protocol = m_server->protocolString();
  const auto helloMessage = protocol + kMsgHelloArgs;

  LOG_INFO("saying hello as %s, protocol v%d.%d", protocol.c_str(), kProtocolMajorVersion, kProtocolMinorVersion);
  ProtocolUtil::writef(m_stream, helloMessage.c_str(), kProtocolMajorVersion, kProtocolMinorVersion);
}

void ClientProxyUnknown::scheduleBarrierHello()
{
  EventQueueTimer *timer = m_events->newOneShotTimer(0.0, nullptr);
  m_events->addHandler(EventTypes::Timer, timer, [this, timer](const auto &) {
    m_events->removeHandler(EventTypes::Timer, timer);
    m_events->deleteTimer(timer);
    if (m_stream == nullptr) {
      return;
    }
    sendBarrierHello();
    scheduleHandshakeOutputFlush();
  });
}

void ClientProxyUnknown::scheduleHandshakeOutputFlush()
{
  if (m_stream == nullptr) {
    return;
  }
  EventQueueTimer *timer = m_events->newOneShotTimer(0.0, nullptr);
  m_events->addHandler(EventTypes::Timer, timer, [this, timer](const auto &) {
    m_events->removeHandler(EventTypes::Timer, timer);
    m_events->deleteTimer(timer);
    if (m_stream == nullptr) {
      return;
    }
    m_stream->flush();
    if (m_stream->isReady()) {
      m_events->addEvent(Event(EventTypes::StreamInputReady, m_stream->getEventTarget()));
    }
  });
}

void ClientProxyUnknown::scheduleScreenCatalogRetry()
{
  EventQueueTimer *timer = m_events->newOneShotTimer(0.0, nullptr);
  m_events->addHandler(EventTypes::Timer, timer, [this, timer](const auto &) {
    m_events->removeHandler(EventTypes::Timer, timer);
    m_events->deleteTimer(timer);
    if (m_stream == nullptr || !m_awaitingScreenCatalog) {
      return;
    }
    handleData();
  });
}

ClientProxyUnknown::~ClientProxyUnknown()
{
  removeHandlers();
  removeTimer();
  delete m_stream;
  delete m_proxy;
}

ClientProxy *ClientProxyUnknown::orphanClientProxy()
{
  if (m_ready) {
    removeHandlers();
    ClientProxy *proxy = m_proxy;
    m_proxy = nullptr;
    return proxy;
  } else {
    return nullptr;
  }
}

void ClientProxyUnknown::sendSuccess()
{
  m_ready = true;
  removeTimer();
  m_events->addEvent(Event(EventTypes::ClientProxyUnknownSuccess, this));
}

void ClientProxyUnknown::sendFailure()
{
  delete m_proxy;
  m_proxy = nullptr;
  m_ready = false;
  removeHandlers();
  removeTimer();
  m_events->addEvent(Event(EventTypes::ClientProxyUnknownFailure, this));
}

void ClientProxyUnknown::addStreamHandlers()
{
  assert(m_stream != nullptr);
  m_events->addHandler(EventTypes::StreamInputReady, m_stream->getEventTarget(), [this](const auto &) {
    handleData();
  });
  m_events->addHandler(EventTypes::StreamOutputError, m_stream->getEventTarget(), [this](const auto &) {
    handleWriteError();
  });
  m_events->addHandler(EventTypes::StreamInputShutdown, m_stream->getEventTarget(), [this](const auto &) {
    handleDisconnect();
  });
  m_events->addHandler(EventTypes::StreamInputFormatError, m_stream->getEventTarget(), [this](const auto &) {
    handleDisconnect();
  });
  m_events->addHandler(EventTypes::StreamOutputShutdown, m_stream->getEventTarget(), [this](const auto &) {
    handleWriteError();
  });
}

void ClientProxyUnknown::addProxyHandlers()
{
  assert(m_proxy != nullptr);

  m_events->addHandler(EventTypes::ClientProxyReady, m_proxy, [this](const auto &) { sendSuccess(); });
  m_events->addHandler(EventTypes::ClientProxyDisconnected, m_proxy, [this](const auto &) { handleDisconnect(); });
}

void ClientProxyUnknown::removeHandlers()
{
  using enum EventTypes;
  if (m_stream != nullptr) {
    m_events->removeHandler(StreamInputReady, m_stream->getEventTarget());
    m_events->removeHandler(StreamOutputError, m_stream->getEventTarget());
    m_events->removeHandler(StreamInputShutdown, m_stream->getEventTarget());
    m_events->removeHandler(StreamInputFormatError, m_stream->getEventTarget());
    m_events->removeHandler(StreamOutputShutdown, m_stream->getEventTarget());
  }
  if (m_proxy != nullptr) {
    m_events->removeHandler(ClientProxyReady, m_proxy);
    m_events->removeHandler(ClientProxyDisconnected, m_proxy);
  }
}

void ClientProxyUnknown::removeTimer()
{
  if (m_timer != nullptr) {
    m_events->deleteTimer(m_timer);
    m_events->removeHandler(EventTypes::Timer, this);
    m_timer = nullptr;
  }
}

void ClientProxyUnknown::initProxy(const std::string &name, int major, int minor)
{
  if (major == 1) {
    switch (minor) {
    case 0:
      m_proxy = new ClientProxy1_0(name, m_stream, m_events);
      break;

    case 1:
      m_proxy = new ClientProxy1_1(name, m_stream, m_events);
      break;

    case 2:
      m_proxy = new ClientProxy1_2(name, m_stream, m_events);
      break;

    case 3:
      m_proxy = new ClientProxy1_3(name, m_stream, m_events);
      break;

    case 4:
      m_proxy = new ClientProxy1_4(name, m_stream, m_server, m_events);
      break;

    case 5:
      m_proxy = new ClientProxy1_5(name, m_stream, m_server, m_events);
      break;

    case 6:
      m_proxy = new ClientProxy1_6(name, m_stream, m_server, m_events);
      break;

    case 7:
      m_proxy = new ClientProxy1_7(name, m_stream, m_server, m_events);
      break;

    case 8:
      m_proxy = new ClientProxy1_8(name, m_stream, m_server, m_events);
      break;

    case 9:
      m_proxy = new ClientProxy1_9(name, m_stream, m_server, m_events);
      break;

    case 10:
      m_proxy = new ClientProxy1_9(name, m_stream, m_server, m_events);
      break;

    default:
      break;
    }
  }

  // hangup (with error) if version isn't supported
  if (m_proxy == nullptr) {
    throw IncompatibleClientException(major, minor);
  }
}

void ClientProxyUnknown::completeProxyHandshake(const std::string &name, int major, int minor,
                                                const std::string &meshHostStableId)
{
  if (minor >= 10 && m_stream != nullptr) {
    const int dataPort = Settings::value(Settings::Core::DataPort).toInt();
    deskflow::clipboard::transport::writeServerDataPort(m_stream, dataPort);
    m_stream->flush();
    LOG_INFO("clipboard data: advertised TCP port %d to \"%s\"", dataPort, name.c_str());
  }

  removeHandlers();

  initProxy(name, major, minor);

  if (m_proxy != nullptr) {
    m_proxy->setPeerProtocolMinor(static_cast<int16_t>(minor));
    if (!meshHostStableId.empty()) {
      m_proxy->setMeshHostStableId(meshHostStableId);
    }
  }

  m_stream = nullptr;

  LOG_VERBOSE("created proxy for client \"%s\" version %d.%d", name.c_str(), major, minor);
  addProxyHandlers();
}

void ClientProxyUnknown::handleData()
{
  using deskflow::connection::PeerHandshakeStep;
  auto &handshake = deskflow::connection::defaultPeerHandshake();

  if (m_awaitingScreenCatalog) {
    m_awaitingScreenCatalog = false;
    LOG_VERBOSE("parsing deferred screen catalog");
    try {
      handshake.setAwaitingCatalogRetry(true);
      const auto step = handshake.consumeServerSideExtensions(m_stream, m_pendingMinor, m_pendingClientName);
      if (step == PeerHandshakeStep::AwaitMoreData) {
        m_awaitingScreenCatalog = true;
        return;
      }
      const auto meshHostStableId = handshake.lastResult().meshHostStableId.toStdString();
      completeProxyHandshake(m_pendingClientName, m_pendingMajor, m_pendingMinor, meshHostStableId);
      return;
    } catch (IncompatibleClientException &e) {
      LOG_WARN("client \"%s\" has incompatible version %d.%d)", m_pendingClientName.c_str(), e.getMajor(), e.getMinor());
      ProtocolUtil::writef(m_stream, kMsgEIncompatible, kProtocolMajorVersion, kProtocolMinorVersion);
    } catch (BadClientException &) {
      LOG_WARN("protocol error from client \"%s\"", m_pendingClientName.c_str());
      ProtocolUtil::writef(m_stream, kMsgEBad);
    } catch (BaseException &e) {
      LOG_WARN("error communicating with client \"%s\": %s", m_pendingClientName.c_str(), e.what());
    }
    sendFailure();
    return;
  }

  LOG_VERBOSE("parsing hello reply");

  std::string name("<unknown>");

  try {
    // limit the maximum length of the hello
    if (uint32_t n = m_stream->getSize(); n > kMaxHelloLength) {
      LOG_VERBOSE("hello reply too long");
      throw BadClientException();
    }

    // parse the reply to hello
    int16_t major;
    int16_t minor;
    if (std::string protocolName; !ProtocolUtil::readf(m_stream, kMsgHelloBack, &protocolName, &major, &minor, &name)) {
      throw BadClientException();
    }

    // disallow invalid version numbers
    if (major <= 0 || minor < 0) {
      throw IncompatibleClientException(major, minor);
    }

    handshake.setAwaitingCatalogRetry(false);
    const auto step = handshake.consumeServerSideExtensions(m_stream, minor, name);
    if (step == PeerHandshakeStep::AwaitMoreData) {
      m_screenCatalogWaitAttempted = true;
      m_awaitingScreenCatalog = true;
      m_pendingClientName = name;
      m_pendingMajor = major;
      m_pendingMinor = minor;
      // Peer may send no screen catalog (empty local identity). Re-enter consume with retry
      // so Barrier19 completes without blocking on StreamInputReady that never arrives.
      scheduleScreenCatalogRetry();
      return;
    }
    const auto meshHostStableId = handshake.lastResult().meshHostStableId.toStdString();
    completeProxyHandshake(name, major, minor, meshHostStableId);
    return;
  } catch (IncompatibleClientException &e) {
    // client is incompatible
    LOG_WARN("client \"%s\" has incompatible version %d.%d)", name.c_str(), e.getMajor(), e.getMinor());
    ProtocolUtil::writef(m_stream, kMsgEIncompatible, kProtocolMajorVersion, kProtocolMinorVersion);
  } catch (BadClientException &) {
    // client not behaving
    LOG_WARN("protocol error from client \"%s\"", name.c_str());
    ProtocolUtil::writef(m_stream, kMsgEBad);
  } catch (BaseException &e) {
    // misc error
    LOG_WARN("error communicating with client \"%s\": %s", name.c_str(), e.what());
  }
  sendFailure();
}

void ClientProxyUnknown::handleWriteError()
{
  LOG_INFO("error communicating with new client");
  sendFailure();
}

void ClientProxyUnknown::handleTimeout()
{
  LOG_INFO("new client is unresponsive");
  sendFailure();
}

void ClientProxyUnknown::handleDisconnect()
{
  LOG_INFO("new client disconnected");
  sendFailure();
}
