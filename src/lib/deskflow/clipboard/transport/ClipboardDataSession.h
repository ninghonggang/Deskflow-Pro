/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/ClipboardChunk.h"
#include "deskflow/ClipboardSender.h"
#include "deskflow/clipboard/ClipboardTransferGate.h"

#include <QString>
#include "deskflow/ClipboardTypes.h"
#include "deskflow/clipboard/transport/IClipboardDataSession.h"

#include <array>
#include <functional>
#include <memory>
#include <optional>
#include <string>

class IEventQueue;
class ISocketFactory;
class NetworkAddress;
namespace deskflow {
class IStream;
}

namespace deskflow::clipboard::transport {

using ClipboardDataReceivedFn = std::function<void(ClipboardID id, uint32_t seq, std::string payload)>;

/** Second TLS session for clipboard bulk (Epic CT). */
class ClipboardDataSession final : public IClipboardDataSession
{
public:
  ClipboardDataSession(deskflow::IStream *stream, IEventQueue *events, std::string peerLabel, bool isServer);
  ~ClipboardDataSession() override;

  ClipboardDataSession(const ClipboardDataSession &) = delete;
  ClipboardDataSession &operator=(const ClipboardDataSession &) = delete;

  [[nodiscard]] bool isReady() const override
  {
    return m_ready;
  }

  [[nodiscard]] bool transferInFlight() const;
  [[nodiscard]] bool transferInFlight(ClipboardID lane) const;
  [[nodiscard]] const std::string &peerLabel() const
  {
    return m_peerLabel;
  }

  void setMaxReceiveBytes(size_t bytes)
  {
    m_maxReceiveBytes = bytes;
  }

  void setOnClipboardReceived(ClipboardDataReceivedFn handler);
  void setOnClosed(std::function<void()> handler);
  void clearOnClosed()
  {
    m_onClosed = nullptr;
  }

  using PeerIdentifiedFn = std::function<void(const std::string &peerName)>;
  void setOnPeerIdentified(PeerIdentifiedFn handler);

  void finishOutbound();

  void sendClipboardPayload(std::string marshalled, ClipboardID id, uint32_t sequence);
  void enqueueClipboardPayload(ClipboardID id, uint32_t seq, std::string marshalled);

  static std::unique_ptr<ClipboardDataSession> connectClient(
      IEventQueue *events, ISocketFactory *socketFactory, const NetworkAddress &controlAddress, int dataPort,
      const std::string &screenName, bool useTls
  );

  static std::unique_ptr<ClipboardDataSession> adoptServer(
      deskflow::IStream *stream, IEventQueue *events, std::string peerLabel
  );

private:
  void wireHandlers();
  void sendPing();
  void handleInputReady();
  void pumpDclpReceive();
  void flushDeferred();
  void dispatchGateSend(ClipboardID lane, uint32_t seq, std::string payload);
  void onLaneSendFinished(ClipboardID lane);
  void close();

  deskflow::IStream *m_stream = nullptr;
  IEventQueue *m_events = nullptr;
  std::string m_peerLabel;
  bool m_isServer = false;
  bool m_ready = false;
  bool m_closed = false;
  bool m_pingSent = false;
  std::unique_ptr<ClipboardSender> m_sender;
  deskflow::clipboard::ClipboardTransferGate m_gate;
  std::string m_receiveCache;
  ClipboardChunkAssemblyState m_receiveAssembly;
  ClipboardDataReceivedFn m_onReceived;
  PeerIdentifiedFn m_onPeerIdentified;
  std::function<void()> m_onClosed;
  std::array<std::optional<deskflow::clipboard::ClipboardTransferJob>, kClipboardEnd> m_deferred{};
  size_t m_maxReceiveBytes = 32 * 1024 * 1024;
};

} // namespace deskflow::clipboard::transport