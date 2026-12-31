/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/clipboard/transport/ClipboardDataSession.h"

#include "arch/Arch.h"
#include "base/EventTypes.h"
#include "base/IEventQueue.h"
#include "base/Log.h"
#include "deskflow/ClipboardChunk.h"
#include "deskflow/DeskflowException.h"
#include "deskflow/PacketStreamFilter.h"
#include "deskflow/ProtocolTypes.h"
#include "deskflow/ProtocolUtil.h"
#include "io/IStream.h"
#include "base/EventQueueTimer.h"
#include "net/IDataSocket.h"
#include "net/ISocketFactory.h"
#include "net/NetworkAddress.h"
#include "net/SecurityLevel.h"

#include <cstring>
#include <utility>

namespace deskflow::clipboard::transport {

namespace {

constexpr int kMaxPeerNameLength = 128;

bool readMessageCode(deskflow::IStream *stream, char out[4])
{
  const uint32_t n = stream->read(out, 4);
  return n == 4;
}

} // namespace

ClipboardDataSession::ClipboardDataSession(
    deskflow::IStream *stream, IEventQueue *events, std::string peerLabel, bool isServer
)
    : m_stream(stream),
      m_events(events),
      m_peerLabel(std::move(peerLabel)),
      m_isServer(isServer)
{
  wireHandlers();
}

ClipboardDataSession::~ClipboardDataSession()
{
  close();
  delete m_stream;
  m_stream = nullptr;
}

void ClipboardDataSession::setOnClosed(std::function<void()> handler)
{
  m_onClosed = std::move(handler);
}

bool ClipboardDataSession::transferInFlight() const
{
  for (ClipboardID id = 0; id < kClipboardEnd; ++id) {
    if (m_gate.inFlight(id)) {
      return true;
    }
  }
  return m_sender != nullptr && m_sender->isSending();
}

bool ClipboardDataSession::transferInFlight(ClipboardID lane) const
{
  return m_gate.inFlight(lane) || (m_sender != nullptr && m_sender->isSending());
}

void ClipboardDataSession::setOnClipboardReceived(ClipboardDataReceivedFn handler)
{
  m_onReceived = std::move(handler);
}

void ClipboardDataSession::setOnPeerIdentified(PeerIdentifiedFn handler)
{
  m_onPeerIdentified = std::move(handler);
}

void ClipboardDataSession::finishOutbound()
{
  if (m_sender != nullptr) {
    m_sender->sendRemaining();
  }
}

void ClipboardDataSession::dispatchGateSend(ClipboardID id, uint32_t sequence, std::string marshalled)
{
  if (!m_ready || m_stream == nullptr) {
    return;
  }
  if (marshalled.size() <= 4) {
    onLaneSendFinished(id);
    return;
  }
  if (!m_sender) {
    m_sender = std::make_unique<ClipboardSender>(m_events, m_stream, QString::fromStdString(m_peerLabel));
    m_sender->setOnFinished([this](ClipboardID lane, uint32_t seq) {
      Q_UNUSED(seq);
      onLaneSendFinished(lane);
    });
  }
  LOG_DEBUG(
      "clipboard data: DCLP id=%d seq=%u bytes=%zu to \"%s\"", static_cast<int>(id), sequence, marshalled.size(),
      m_peerLabel.c_str()
  );
  m_sender->sendClipboard(std::move(marshalled), id, sequence);
}

void ClipboardDataSession::onLaneSendFinished(ClipboardID lane)
{
  if (const auto next = m_gate.onSendFinished(lane)) {
    dispatchGateSend(next->lane, next->seq, std::move(next->payload));
  }
}

void ClipboardDataSession::sendClipboardPayload(std::string marshalled, ClipboardID id, uint32_t sequence)
{
  enqueueClipboardPayload(id, sequence, std::move(marshalled));
}

void ClipboardDataSession::enqueueClipboardPayload(ClipboardID id, uint32_t seq, std::string marshalled)
{
  if (id >= kClipboardEnd) {
    return;
  }
  if (!m_ready) {
    m_deferred[id] = deskflow::clipboard::ClipboardTransferJob{id, seq, std::move(marshalled)};
    LOG_DEBUG("clipboard data: deferred send id=%d seq=%u (session not ready)", static_cast<int>(id), seq);
    return;
  }
  if (auto job = m_gate.requestSend(id, seq, std::move(marshalled))) {
    dispatchGateSend(job->lane, job->seq, std::move(job->payload));
    return;
  }
  LOG_DEBUG("clipboard data: lane %d send queued behind in-flight transfer", static_cast<int>(id));
}

std::unique_ptr<ClipboardDataSession> ClipboardDataSession::adoptServer(
    deskflow::IStream *stream, IEventQueue *events, std::string peerLabel
)
{
  if (stream == nullptr || events == nullptr) {
    return nullptr;
  }
  return std::unique_ptr<ClipboardDataSession>(new ClipboardDataSession(stream, events, std::move(peerLabel), true));
}

std::unique_ptr<ClipboardDataSession> ClipboardDataSession::connectClient(
    IEventQueue *events, ISocketFactory *socketFactory, const NetworkAddress &controlAddress, int dataPort,
    const std::string &screenName, bool useTls
)
{
  if (events == nullptr || socketFactory == nullptr || dataPort <= 0) {
    return nullptr;
  }
  if (controlAddress.getAddress() == nullptr) {
    return nullptr;
  }

  NetworkAddress dataAddress(controlAddress.getHostname(), dataPort);
  dataAddress.resolve();

  try {
    const auto securityLevel = useTls ? SecurityLevel::PeerAuth : SecurityLevel::PlainText;
    IDataSocket *socket = socketFactory->create(ARCH->getAddrFamily(dataAddress.getAddress()), securityLevel);
    auto *stream = new PacketStreamFilter(events, socket, true);

    auto session = std::unique_ptr<ClipboardDataSession>(
        new ClipboardDataSession(stream, events, screenName, false)
    );

    const auto onSecure = [sessionRaw = session.get()]() {
      if (sessionRaw != nullptr) {
        sessionRaw->sendPing();
      }
    };

    if (useTls) {
      events->addHandler(EventTypes::DataSocketSecureConnected, stream->getEventTarget(), [onSecure](const auto &) {
        onSecure();
      });
    } else {
      events->addHandler(EventTypes::DataSocketConnected, stream->getEventTarget(), [onSecure](const auto &) {
        onSecure();
      });
    }

    events->addHandler(
        EventTypes::DataSocketConnectionFailed, stream->getEventTarget(),
        [](const auto &) { LOG_WARN("clipboard data: TCP connect failed"); }
    );

    socket->connect(dataAddress);
    LOG_INFO(
        "clipboard data: connecting to %s:%d", dataAddress.getHostname().c_str(), dataAddress.getPort()
    );
    return session;
  } catch (const BaseException &e) {
    LOG_WARN("clipboard data: connect exception: %s", e.what());
    return nullptr;
  }
}

void ClipboardDataSession::wireHandlers()
{
  if (m_stream == nullptr || m_events == nullptr) {
    return;
  }
  m_events->addHandler(EventTypes::StreamInputReady, m_stream->getEventTarget(), [this](const auto &) {
    handleInputReady();
  });
  m_events->addHandler(EventTypes::StreamInputShutdown, m_stream->getEventTarget(), [this](const auto &) {
    close();
  });
  m_events->addHandler(EventTypes::SocketDisconnected, m_stream->getEventTarget(), [this](const auto &) {
    close();
  });
}

void ClipboardDataSession::sendPing()
{
  if (m_stream == nullptr || m_pingSent) {
    return;
  }
  m_pingSent = true;
  std::string name = m_peerLabel;
  if (name.size() > kMaxPeerNameLength) {
    name.resize(kMaxPeerNameLength);
  }
  ProtocolUtil::writef(m_stream, kMsgDDataPing, &name);
  m_stream->flush();
  LOG_DEBUG("clipboard data: sent CDPN (%s)", m_peerLabel.c_str());
}

void ClipboardDataSession::flushDeferred()
{
  for (ClipboardID id = 0; id < kClipboardEnd; ++id) {
    if (!m_deferred[id]) {
      continue;
    }
    auto job = std::move(*m_deferred[id]);
    m_deferred[id].reset();
    enqueueClipboardPayload(job.lane, job.seq, std::move(job.payload));
  }
}

void ClipboardDataSession::pumpDclpReceive()
{
  if (!m_ready || m_stream == nullptr || !m_onReceived) {
    return;
  }
  while (m_stream->isReady()) {
    ClipboardID id = 0;
    uint32_t seq = 0;
    const auto state = ClipboardChunk::assemble(
        m_stream, m_receiveCache, id, seq, m_receiveAssembly, m_maxReceiveBytes
    );
    if (state == TransferState::Finished) {
      m_onReceived(id, seq, std::move(m_receiveCache));
      m_receiveCache.clear();
      m_receiveCache.shrink_to_fit();
      m_receiveAssembly = {};
      continue;
    }
    if (state == TransferState::InProgress || state == TransferState::Started) {
      continue;
    }
    break;
  }
}

void ClipboardDataSession::handleInputReady()
{
  if (m_stream == nullptr) {
    return;
  }

  if (m_ready) {
    pumpDclpReceive();
    return;
  }

  char code[4];
  while (readMessageCode(m_stream, code)) {
    if (std::memcmp(code, "CDPN", 4) == 0) {
      std::string remoteName;
      if (!ProtocolUtil::readf(m_stream, kMsgDDataPing + 4, &remoteName)) {
        LOG_WARN("clipboard data: malformed CDPN");
        close();
        return;
      }
      if (m_isServer && remoteName != "<data-peer>") {
        m_peerLabel = remoteName;
      }
      LOG_DEBUG("clipboard data: received CDPN from \"%s\"", remoteName.c_str());
      ProtocolUtil::writef(m_stream, kMsgDDataPong);
      m_stream->flush();
      m_ready = true;
      LOG_INFO("clipboard data: session ready (peer \"%s\")", remoteName.c_str());
      if (m_onPeerIdentified) {
        m_onPeerIdentified(m_peerLabel);
      }
      if (m_closed || m_stream == nullptr) {
        return;
      }
      flushDeferred();
      pumpDclpReceive();
    } else if (std::memcmp(code, "CDPO", 4) == 0) {
      m_ready = true;
      LOG_INFO("clipboard data: session ready (pong, peer \"%s\")", m_peerLabel.c_str());
      flushDeferred();
      pumpDclpReceive();
    } else {
      LOG_WARN(
          "clipboard data: unexpected message %c%c%c%c", code[0], code[1], code[2], code[3]
      );
      while (m_stream->read(nullptr, 4) != 0) {
      }
      close();
      return;
    }
  }
}

void ClipboardDataSession::close()
{
  if (m_closed) {
    return;
  }
  m_closed = true;
  m_sender.reset();
  m_gate.reset();
  m_deferred.fill(std::nullopt);
  m_ready = false;
  std::function<void()> closedHandler;
  if (m_onClosed) {
    closedHandler = std::move(m_onClosed);
    m_onClosed = nullptr;
  }
  if (m_stream == nullptr) {
    if (closedHandler && m_events) {
      EventQueueTimer *timer = m_events->newOneShotTimer(0.0, nullptr);
      IEventQueue *events = m_events;
      events->addHandler(EventTypes::Timer, timer, [events, timer, closedHandler = std::move(closedHandler)](
                                                      const auto &
                                                  ) mutable {
        events->removeHandler(EventTypes::Timer, timer);
        events->deleteTimer(timer);
        closedHandler();
      });
    }
    return;
  }
  if (m_events != nullptr) {
    m_events->removeHandler(EventTypes::StreamInputReady, m_stream->getEventTarget());
    m_events->removeHandler(EventTypes::StreamInputShutdown, m_stream->getEventTarget());
    m_events->removeHandler(EventTypes::SocketDisconnected, m_stream->getEventTarget());
    m_events->removeHandler(EventTypes::DataSocketConnected, m_stream->getEventTarget());
    m_events->removeHandler(EventTypes::DataSocketSecureConnected, m_stream->getEventTarget());
    m_events->removeHandler(EventTypes::DataSocketConnectionFailed, m_stream->getEventTarget());
  }
  m_stream->close();
  m_stream = nullptr;
  if (closedHandler && m_events) {
    EventQueueTimer *timer = m_events->newOneShotTimer(0.0, nullptr);
    IEventQueue *events = m_events;
    events->addHandler(EventTypes::Timer, timer, [events, timer, closedHandler = std::move(closedHandler)](
                                                    const auto &
                                                ) mutable {
      events->removeHandler(EventTypes::Timer, timer);
      events->deleteTimer(timer);
      closedHandler();
    });
  }
}

} // namespace deskflow::clipboard::transport