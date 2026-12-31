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
#include "net/IDataSocket.h"
#include "net/ISocketFactory.h"
#include "net/NetworkAddress.h"
#include "net/SecurityLevel.h"

#include <cstring>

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
}

bool ClipboardDataSession::transferInFlight() const
{
  return m_sender != nullptr && m_sender->isSending();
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

void ClipboardDataSession::sendClipboardPayload(std::string marshalled, ClipboardID id, uint32_t sequence)
{
  if (!m_ready || m_stream == nullptr) {
    LOG_WARN("clipboard data: send before session ready");
    return;
  }
  if (transferInFlight()) {
    LOG_DEBUG("clipboard data: transfer in progress, skip send id=%d", static_cast<int>(id));
    return;
  }
  if (marshalled.size() <= 4) {
    return;
  }
  if (!m_sender) {
    m_sender = std::make_unique<ClipboardSender>(m_events, m_stream, QString::fromStdString(m_peerLabel));
  }
  LOG_DEBUG(
      "clipboard data: DCLP id=%d seq=%u bytes=%zu to \"%s\"", static_cast<int>(id), sequence, marshalled.size(),
      m_peerLabel.c_str()
  );
  m_sender->sendClipboard(std::move(marshalled), id, sequence);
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
      if (!ProtocolUtil::readf(m_stream, kMsgDDataPing, &remoteName)) {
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
      pumpDclpReceive();
    } else if (std::memcmp(code, "CDPO", 4) == 0) {
      if (!ProtocolUtil::readf(m_stream, kMsgDDataPong)) {
        LOG_WARN("clipboard data: malformed CDPO");
        close();
        return;
      }
      m_ready = true;
      LOG_INFO("clipboard data: session ready (pong, peer \"%s\")", m_peerLabel.c_str());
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
  m_sender.reset();
  if (m_stream == nullptr) {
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
  delete m_stream;
  m_stream = nullptr;
  m_ready = false;
}

} // namespace deskflow::clipboard::transport