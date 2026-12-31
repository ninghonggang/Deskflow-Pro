/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2025 - 2026 Deskflow Developers
 * SPDX-FileCopyrightText: (C) 2012 - 2016, 2026 Synergy App Ltd
 * SPDX-FileCopyrightText: (C) 2002 Chris Schoeneman
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/IClient.h"

#include "base/Event.h"
#include "base/EventTypes.h"
#include "common/Enums.h"
#include "deskflow/IClipboard.h"
#include "net/NetworkAddress.h"

#include <climits>
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace deskflow::clipboard::transport {
class ClipboardDataSession;
}

namespace deskflow::clipboard {
class IClipboardEchoPolicy;
class IFilePromiseProvider;
}

class Event;
class EventQueueTimer;
namespace deskflow {
class Computer;
}
class ServerProxy;
class IDataSocket;
class ISocketFactory;
namespace deskflow {
class IStream;
}
class IEventQueue;
class Thread;
class TCPSocket;

//! Deskflow client
/*!
This class implements the top-level client algorithms for deskflow.
*/
class Client : public IClient
{
public:
  class DisconnectRequest : public EventData
  {
  public:
    enum class Kind
    {
      Disconnect,
      Refuse
    };

    DisconnectRequest(Kind kind, const char *message);
    DisconnectRequest(deskflow::core::ConnectionRefusal reason, const char *message);

    Kind kind() const
    {
      return m_kind;
    }

    deskflow::core::ConnectionRefusal refusalReason() const
    {
      return m_refusalReason;
    }

    const char *message() const
    {
      return m_message.empty() ? nullptr : m_message.c_str();
    }

  private:
    Kind m_kind = Kind::Disconnect;
    deskflow::core::ConnectionRefusal m_refusalReason = deskflow::core::ConnectionRefusal::ProtocolError;
    std::string m_message;
  };

  class FailInfo
  {
  public:
    explicit FailInfo(const char *what) : m_what(what)
    {
      // do nothing
    }
    bool m_retry = false;
    QString m_what;
  };

public:
  /*!
  This client will attempt to connect to the server using \p name
  as its name and \p address as the server's address and \p factory
  to create the socket.  \p computer is    the local computer.
  */
  Client(
      IEventQueue *events, const std::string &name, const NetworkAddress &address, ISocketFactory *socketFactory,
      deskflow::Computer *computer
  );
  Client(Client const &) = delete;
  Client(Client &&) = delete;
  ~Client() override;

  Client &operator=(Client const &) = delete;
  Client &operator=(Client &&) = delete;

  //! @name manipulators
  //@{

  //! Connect to server
  /*!
  Starts an attempt to connect to the server.  This is ignored if
  the client is trying to connect or is already connected.
  */
  void connect(size_t addressIndex = 0);
  void setServerAddress(const NetworkAddress &address);

  //! Disconnect
  /*!
  Disconnects from the server with an optional error message.
  */
  void disconnect(const char *msg);

  //! Refuse connection
  /*!
  Disconnects from the server with an optional error message.
  Unlike disconnect this function doesn't try to use other ip addresses
  */
  void refuseConnection(deskflow::core::ConnectionRefusal reason, const char *msg);

  //! Notify of handshake complete
  /*!
  Notifies the client that the connection handshake has completed.
  */
  virtual void handshakeComplete();

  //! Ask the peer server to switch to \p targetScreen (mesh INSW).
  void sendInputSwitchHint(const QString &targetScreen);

  /** Control channel CDPT (protocol 1.10+). */
  void onServerClipboardDataPort(int port);
  /** Dial peer dataPort if CDPT was received but the TLS session is not up yet (Epic CT). */
  void ensureClipboardDataSession();

  [[nodiscard]] deskflow::clipboard::transport::ClipboardDataSession *clipboardDataSession() const;
  deskflow::clipboard::IClipboardEchoPolicy &clipboardEchoPolicy();
  [[nodiscard]] const deskflow::clipboard::IClipboardEchoPolicy &clipboardEchoPolicy() const;

  //@}
  //! @name accessors
  //@{

  //! Test if connected
  /*!
  Returns true if the client is successfully connected to the server.
  */
  bool isConnected() const;

  //! Test if connecting
  /*!
  Returns true if the client is currently attempting to connect to
  the server.
  */
  bool isConnecting() const;

  //! Get address of server
  /*!
  Returns the address of the server the client is connected (or wants
  to connect) to.
  */
  NetworkAddress getServerAddress() const;

  //! Return last resolved adresses count
  size_t getLastResolvedAddressesCount() const
  {
    return m_resolvedAddressesCount;
  }
  size_t getMaximumClipboardReceiveSizeBytes() const;

  bool clipboardEnabled() const
  {
    return m_enableClipboard;
  }

  //! Mesh-outbound session: push eager clipboard captured by the local server core to the authority server.
  void relayEagerClipboardToAuthority(ClipboardID id, uint32_t seq, const std::string &marshalled);

  //! True when the server understands lazy file clipboard offers (protocol 1.9).
  bool serverSupportsFileClipboard() const
  {
    return m_serverFileClipboard;
  }
  //! Source paths captured when this client advertised a file offer.
  const std::vector<std::string> &fileOfferPaths(ClipboardID id) const
  {
    return m_fileOfferPaths[id];
  }
  //! Sequence number of the last file offer advertised for clipboard \p id.
  uint32_t fileOfferSeq(ClipboardID id) const
  {
    return m_fileOfferSeq[id];
  }
  //! Forget the local file offer of clipboard \p id (new copy or disconnect).
  void clearFileOffer(ClipboardID id)
  {
    m_fileOfferPaths[id].clear();
    m_fileOfferDescriptor[id].clear();
    m_fileOfferSeq[id] = 0;
  }
  //! Absolute paths of the files currently on this computer's clipboard.
  bool getClipboardFilePaths(ClipboardID id, std::vector<std::string> &paths) const;
  //! Install/remove a lazy file offer from the server on this computer's clipboard.
  bool setFilePromise(
      const std::vector<std::string> &itemNames, std::shared_ptr<deskflow::clipboard::IFilePromiseProvider> provider
  );
  void clearFilePromise();

  //@}

  // IComputer overrides
  void *getEventTarget() const final;
  bool getClipboard(ClipboardID id, IClipboard *) const override;
  void getShape(int32_t &x, int32_t &y, int32_t &width, int32_t &height) const override;
  void getCursorPos(int32_t &x, int32_t &y) const override;

  // IClient overrides
  void enter(int32_t xAbs, int32_t yAbs, uint32_t seqNum, KeyModifierMask mask, bool forScreensaver) override;
  bool leave() override;
  void setClipboard(ClipboardID, const IClipboard *) override;
  void grabClipboard(ClipboardID, uint32_t seqNum = 0) override;
  void setClipboardDirty(ClipboardID, bool) override;
  void keyDown(KeyID, KeyModifierMask, KeyButton, const std::string &) override;
  void keyRepeat(KeyID, KeyModifierMask, int32_t count, KeyButton, const std::string &lang) override;
  void keyUp(KeyID, KeyModifierMask, KeyButton) override;
  void mouseDown(ButtonID) override;
  void mouseUp(ButtonID) override;
  void mouseMove(int32_t xAbs, int32_t yAbs) override;
  void mouseRelativeMove(int32_t xRel, int32_t yRel) override;
  void mouseWheel(int32_t xDelta, int32_t yDelta) override;
  void screensaver(bool activate) override;
  void resetOptions() override;
  void setOptions(const OptionsList &options) override;
  std::string getName() const override;

private:
  void saveRelativeRestorePosition();
  void sendClipboard(ClipboardID);
  void sendEvent(deskflow::EventTypes);
  void sendConnectionFailedEvent(const char *msg);
  void setupConnecting();
  void setupConnection();
  bool setupComputer(int16_t protocolMinor);
  void setupTimer();
  void cleanup();
  void cleanupConnecting();
  void cleanupConnection();
  void cleanupComputer();
  void cleanupTimer();
  void cleanupStream();
  void syncLazyFileClipboardPolicy();
  void handleConnected();
  void handleConnectionFailed(const Event &event);
  void handleConnectTimeout();
  void handleOutputError();
  void handleDisconnected();
  void handleDisconnectRequested(const Event &event);
  void handleShapeChanged();
  void handleClipboardGrabbed(const Event &event);
  void handleHello();
  /** Avoid TCPSocket::flush on the event thread (deadlocks TLS doWrite on Windows mesh outbound). */
  void scheduleHandshakeOutputFlush();
  void handleSuspend();
  void handleResume();
  void sendClipboardThread(void *);
  void bindNetworkInterface(IDataSocket *socket) const;
  void resetClipboardDataSession();
  void scheduleClipboardDataRedial();
  void handleClipboardDataRedialTimer();

private:
  std::string m_name;
  NetworkAddress m_serverAddress;
  ISocketFactory *m_socketFactory = nullptr;
  deskflow::Computer *m_computer = nullptr;
  deskflow::IStream *m_stream = nullptr;
  EventQueueTimer *m_timer = nullptr;
  ServerProxy *m_server = nullptr;
  bool m_ready = false;
  bool m_active = false;
  bool m_suspended = false;
  bool m_connectOnResume = false;
  bool m_ownClipboard[kClipboardEnd];
  bool m_sentClipboard[kClipboardEnd];
  IClipboard::Time m_timeClipboard[kClipboardEnd];
  std::string m_dataClipboard[kClipboardEnd];
  //! Server understands lazy file clipboard offers (protocol 1.9).
  bool m_serverFileClipboard = false;
  bool m_lazyFileClipboardEffective = false;
  //! Source paths captured when this client advertised a file offer.
  std::vector<std::string> m_fileOfferPaths[kClipboardEnd];
  //! Descriptor of the last file offer sent for each clipboard.
  std::string m_fileOfferDescriptor[kClipboardEnd];
  //! Sequence number of the last file offer sent for each clipboard.
  uint32_t m_fileOfferSeq[kClipboardEnd] = {};
  IEventQueue *m_events = nullptr;
  bool m_useSecureNetwork = false;
  bool m_enableClipboard = true;
  bool m_meshOutboundSession = false;
  bool m_relativeMouseMoves = false;
  bool m_hasRelativeRestorePosition = false;
  int32_t m_relativeRestoreX = 0;
  int32_t m_relativeRestoreY = 0;
  size_t m_maximumClipboardSize = INT_MAX;
  size_t m_resolvedAddressesCount = 0;
  int m_advertisedClipboardDataPort = 0;
  std::unique_ptr<deskflow::clipboard::transport::ClipboardDataSession> m_clipboardDataSession;
  std::unique_ptr<deskflow::clipboard::IClipboardEchoPolicy> m_clipboardEchoPolicy;
  EventQueueTimer *m_clipboardDataRedialTimer = nullptr;
  int m_clipboardDataRedialAttempt = 0;
};
