/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2025 Deskflow Developers
 * SPDX-FileCopyrightText: (C) 2012, 2026 Synergy App Ltd
 * SPDX-FileCopyrightText: (C) 2002 Chris Schoeneman
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "base/Event.h"
#include "base/Stopwatch.h"
#include "common/NetworkProtocol.h"
#include "deskflow/Clipboard.h"
#include "deskflow/ClipboardTypes.h"
#include "deskflow/FileDrag.h"
#include "deskflow/clipboard/ClipboardOrchestrator.h"
#include "deskflow/clipboard/IClipboardEchoPolicy.h"
#include "deskflow/clipboard/IClipboardHost.h"
#include "deskflow/clipboard/ServerClipboardSlotStore.h"
#include "deskflow/input/ForegroundWindowSwitchProbe.h"
#include "deskflow/input/IInputOwnershipPort.h"
#include "deskflow/input/ServerBootstrapOptions.h"
#include "deskflow/input/SwitchPolicy.h"
#include "deskflow/clipboard/CapabilityRegistry.h"
#include "deskflow/KeyTypes.h"
#include "deskflow/MouseTypes.h"
#include "server/Config.h"
#include "server/ServerClipboardHost.h"

#include <array>
#include <chrono>
#include <climits>
#include <condition_variable>
#include <map>
#include <memory>
#include <mutex>
#include <set>
#include <string>
#include <unordered_set>
#include <vector>

#include <QElapsedTimer>

class BaseClientProxy;
class EventQueueTimer;
class PrimaryClient;
class InputFilter;
namespace deskflow {
class Computer;
}
class IEventQueue;
class Thread;
class ClientListener;
#include "deskflow/platform/IPlatformEventPump.h"
#include "deskflow/platform/IPlatformStartupPolicy.h"
namespace deskflow::fileclip {
class Receiver;
class Sender;
}
namespace deskflow::clipboard::transport {
class ClipboardDataSession;
}

//! Deskflow server
/*!
This class implements the top-level server algorithms for deskflow.
*/
class Server
{
  friend class ServerClipboardHost;
  using ServerConfig = deskflow::server::Config;

public:
  //! Lock cursor to computer data
  class LockCursorToComputerInfo : public EventData
  {
  public:
    enum State
    {
      kOff,
      kOn,
      kToggle
    };

    explicit LockCursorToComputerInfo(State state = kToggle) : m_state(state)
    {
      // do nothing
    }
    ~LockCursorToComputerInfo() override = default; // do nothing

  public:
    State m_state;
  };

  //! Switch to computer data
  class SwitchToComputerInfo : public EventData
  {
  public:
    explicit SwitchToComputerInfo(const std::string &computer) : m_computer(computer)
    {
      // do nothing
    }
    ~SwitchToComputerInfo() override = default; // do nothing

  public:
    std::string m_computer;
  };

  //! Switch in direction data
  class SwitchInDirectionInfo : public EventData
  {
  public:
    explicit SwitchInDirectionInfo(Direction direction) : m_direction(direction)
    {
      // do nothing
    }
    ~SwitchInDirectionInfo() override = default; // do nothing

  public:
    Direction m_direction;
  };

  //! Computer connected data
  class ComputerConnectedInfo
  {
  public:
    explicit ComputerConnectedInfo(std::string computer) : m_computer(computer)
    {
      // do nothing
    }

  public:
    std::string m_computer; // was char[1]
  };

  //! Keyboard broadcast data
  class KeyboardBroadcastInfo : public EventData
  {
  public:
    enum State
    {
      kOff,
      kOn,
      kToggle
    };

    explicit KeyboardBroadcastInfo(State state = kToggle) : m_state(state)
    {
      // do nothing
    }
    KeyboardBroadcastInfo(State state, const std::string &computers) : m_state(state), m_computers(computers)
    {
      // do nothing
    }
    ~KeyboardBroadcastInfo() override = default; // do nothing

  public:
    State m_state;
    std::string m_computers;
  };

  /*!
  Start the server with the configuration \p config and the primary
  client (local computer) \p primaryClient.  The client retains
  ownership of \p primaryClient.
  */
  Server(
      ServerConfig &config, PrimaryClient *primaryClient, deskflow::Computer *computer, IEventQueue *events,
      std::unique_ptr<deskflow::platform::IPlatformEventPump> eventPump = {},
      std::unique_ptr<deskflow::platform::IPlatformStartupPolicy> startupPolicy = {},
      deskflow::input::ServerBootstrapOptions bootstrapOptions = {},
      deskflow::input::SwitchPolicy switchPolicy = {}
  );
  Server(Server const &) = delete;
  Server(Server &&) = delete;
  ~Server();

  Server &operator=(Server const &) = delete;
  Server &operator=(Server &&) = delete;

  //! @name manipulators
  //@{

  //! Set configuration
  /*!
  Change the server's configuration.  Returns true iff the new
  configuration was accepted (it must include the server's name).
  This will disconnect any clients no longer in the configuration.
  */
  bool setConfig(const ServerConfig &);

  //! Add a client
  /*!
  Adds \p client to the server.  The client is adopted and will be
  destroyed when the client disconnects or is disconnected.
  */
  void adoptClient(BaseClientProxy *client);

  //! Disconnect clients
  /*!
  Disconnect clients.  This tells them to disconnect but does not wait
  for them to actually do so.  The server sends the disconnected event
  when they're all disconnected (or immediately if none are connected).
  The caller can also just destroy this object to force the disconnection.
  */
  void disconnect();

  //! Store ClientListener pointer
  void setListener(ClientListener *p)
  {
    m_clientListener = p;
  }

  //@}
  //! @name accessors
  //@{

  //! Get the network protocol
  /*!
  Returns the network protocol used by the server.
  */
  std::string protocolString() const;

  //! Get number of connected clients
  /*!
  Returns the number of connected clients, including the server itself.
  */
  uint32_t getNumClients() const;

  //! Get the list of connected clients
  /*!
  Set the \c list to the names of the currently connected clients.
  */
  void getClients(std::vector<std::string> &list) const;
  void sendConnectedClientsIpc() const;
  size_t getMaximumClipboardSizeBytes() const;

  //! Protocol 1.9 file clipboard: a client advertises the files it owns (metadata only).
  void onFileClipboardOffer(BaseClientProxy *sender, ClipboardID id, uint32_t seq, const std::string &descriptor);
  void onMeshOutboundRelayedFileOffer(
      ClipboardID id, uint32_t seq, const std::string &ownerScreen, const std::string &descriptor
  );
  //! A client pasted: stream the offered files to it (when the primary owns them).
  void onFileClipboardFetch(BaseClientProxy *client, ClipboardID id, uint32_t seq);
  void onFileClipboardChunk(
      BaseClientProxy *client, ClipboardID id, uint32_t seq, uint32_t entryIndex, uint64_t offset,
      const std::string &data
  );
  void onFileClipboardFinish(
      BaseClientProxy *client, ClipboardID id, uint32_t seq, uint32_t entryIndex, const std::string &digest
  );
  void onFileClipboardCancel(BaseClientProxy *client, ClipboardID id, uint32_t seq, uint8_t reason);

  //! Epic CT: attach inbound clipboard data TLS session to a control peer by screen name.
  //! Returns leftover session when the control peer is not connected (caller must close later).
  [[nodiscard]] std::unique_ptr<deskflow::clipboard::transport::ClipboardDataSession> adoptClipboardDataSession(
      std::string peerName, std::unique_ptr<deskflow::clipboard::transport::ClipboardDataSession> session
  );
  [[nodiscard]] deskflow::clipboard::transport::ClipboardDataSession *clipboardDataSessionFor(
      const std::string &peerName
  );
  void dropClipboardDataSession(
      const std::string &peerName, const deskflow::clipboard::transport::ClipboardDataSession *session
  );
  deskflow::clipboard::IClipboardEchoPolicy &clipboardEchoPolicy();
  [[nodiscard]] const deskflow::clipboard::IClipboardEchoPolicy &clipboardEchoPolicy() const;

  //@}

private:
  // get canonical name of client
  std::string getName(const BaseClientProxy *) const;

  // get the sides of the primary computer that have neighbors
  uint32_t getActivePrimarySides() const;

  // returns true iff mouse should be locked to the current computer
  // according to this object only, ignoring what the primary client
  // says.
  bool isLockedToComputerServer() const;

  // returns true iff mouse should be locked to the current m_computer
  // according to this object or the primary client.
  bool isLockedToComputer() const;

  // returns the jump zone of the client
  int32_t getJumpZoneSize(const BaseClientProxy *) const;

  // change the active m_computer
  void switchComputer(BaseClientProxy *, int32_t x, int32_t y, bool forScreenSaver);

  // jump to computer
  void jumpToComputer(BaseClientProxy *);

  // convert pixel position to fraction, using x or y depending on the
  // direction.
  float mapToFraction(const BaseClientProxy *, Direction, int32_t x, int32_t y) const;

  // convert fraction to pixel position, writing only x or y depending
  // on the direction.
  void mapToPixel(const BaseClientProxy *, Direction, float f, int32_t &x, int32_t &y) const;

  // returns true if the client has a neighbor anywhere along the edge
  // indicated by the direction.
  bool hasAnyNeighbor(const BaseClientProxy *, Direction) const;

  // lookup neighboring computer, mapping the coordinate independent of
  // the direction to the neighbor's coordinate space.
  BaseClientProxy *getNeighbor(const BaseClientProxy *, Direction, int32_t &x, int32_t &y) const;

  // lookup neighboring computer.  given a position relative to the
  // source computer, find the computer we should move onto and where.
  // if the position is sufficiently far from the source then we
  // cross multiple computers.  if there is no suitable computer then
  // return nullptr and x,y are not modified.
  BaseClientProxy *mapToNeighbor(BaseClientProxy *, Direction, int32_t &x, int32_t &y) const;

  // adjusts x and y or neither to avoid ending up in a jump zone
  // after entering the client in the given direction.
  void avoidJumpZone(const BaseClientProxy *, Direction, int32_t &x, int32_t &y) const;

  // Nudge off every jump zone that borders a neighbor (corner entries may only
  // map one axis in mapToNeighbor; avoids Mac↔Win ping-pong on shared edges).
  void sanitizeEnterPosition(const BaseClientProxy *dst, int32_t &x, int32_t &y) const;

  // test if a switch is permitted.  this includes testing user
  // options like switch delay and tracking any state required to
  // implement them.  returns true iff a switch is permitted.
  bool isSwitchOkay(BaseClientProxy *dst, Direction, int32_t x, int32_t y, int32_t xActive, int32_t yActive);

  void refreshCachedPrimaryForeground();

  // update switch state due to a mouse move at \p x, \p y that
  // doesn't switch computers.
  void noSwitch(int32_t x, int32_t y);

  // stop switch timers
  void stopSwitch();

  // start two tap switch timer
  void startSwitchTwoTap();

  // arm the two tap switch timer if \p x, \p y is outside the tap zone
  void armSwitchTwoTap(int32_t x, int32_t y);

  // stop the two tap switch timer
  void stopSwitchTwoTap();

  // returns true iff the two tap switch timer is started
  bool isSwitchTwoTapStarted() const;

  // returns true iff should switch because of two tap
  bool shouldSwitchTwoTap() const;

  // start delay switch timer
  void startSwitchWait(int32_t x, int32_t y);

  // stop delay switch timer
  void stopSwitchWait();

  // returns true iff the delay switch timer is started
  bool isSwitchWaitStarted() const;

  // returns the corner (ScreenSwitchCornerMasks) where x,y is on the
  // given client.  corners have the given size.
  uint32_t getCorner(const BaseClientProxy *, int32_t x, int32_t y, int32_t size) const;

  // stop relative mouse moves
  void stopRelativeMoves();

  // send computer options to \c client
  void sendOptions(BaseClientProxy *client) const;

  // process options from configuration
  void processOptions();

  // event handlers
  void handleShapeChanged(BaseClientProxy *client);
  void handleClipboardGrabbed(const Event &event, BaseClientProxy *client);
  void handleClipboardChanged(const Event &event, BaseClientProxy *client);
  void handleKeyDownEvent(const Event &event);
  void handleKeyUpEvent(const Event &event);
  void handleKeyRepeatEvent(const Event &event);
  void handleButtonDownEvent(const Event &event);
  void handleButtonUpEvent(const Event &event);
  void handleMotionPrimaryEvent(const Event &event);
  void handleMotionSecondaryEvent(const Event &event);
  void handleWheelEvent(const Event &event);
  void handleSwitchWaitTimeout();
  void handleClientDisconnected(BaseClientProxy *client);
  void handleClientCloseTimeout(BaseClientProxy *client);
  void handleSwitchToComputerEvent(const Event &event);
  void handleClientInputSwitchHint(const Event &event, BaseClientProxy *sender);
  void handleSwitchInDirectionEvent(const Event &event);
  void handleToggleComputerEvent(const Event &);
  void handleKeyboardBroadcastEvent(const Event &event);
  void handleLockCursorToComputerEvent(const Event &event);

  // event processing
  void onClipboardChanged(const BaseClientProxy *sender, ClipboardID id, uint32_t seqNum);

  void cleanupFileClipboardForClient(BaseClientProxy *client);
  void updateLazyFileClipboard();
  bool peerSupportsLazyFile(const BaseClientProxy *client) const;
  void syncClipboardsWhenMouseIdle();
  void notifyInputMayPaste();
  void syncClipboards();
  void syncFileOfferLanesToActive();
  void syncTextClipboardLanes();
  void syncImageClipboardLanes();
  void syncFileOfferClipboardLanes();
  void syncPrimaryClipboardOsMirror();
  /** Lane seq cursors are per active screen; reset when m_active changes. */
  void resetClipboardLaneSyncIfActiveChanged();
  qint64 msUntilMouseIdle() const;
  void onScreensaver(bool activated);
  void broadcastMeshHostState();
  void onKeyDown(
      KeyID, KeyModifierMask, KeyButton, const std::string &, const char *computers,
      deskflow::input::InputOrigin origin = deskflow::input::InputOrigin::LocalPhysical
  );
  void onKeyUp(
      KeyID, KeyModifierMask, KeyButton, const char *computers,
      deskflow::input::InputOrigin origin = deskflow::input::InputOrigin::LocalPhysical
  );
  void onKeyRepeat(
      KeyID, KeyModifierMask, int32_t, KeyButton, const std::string &,
      deskflow::input::InputOrigin origin = deskflow::input::InputOrigin::LocalPhysical
  );
  void onMouseDown(ButtonID, deskflow::input::InputOrigin origin = deskflow::input::InputOrigin::LocalPhysical);
  void onMouseUp(ButtonID, deskflow::input::InputOrigin origin = deskflow::input::InputOrigin::LocalPhysical);
  bool onMouseMovePrimary(
      int32_t x, int32_t y, deskflow::input::InputOrigin origin = deskflow::input::InputOrigin::LocalPhysical
  );
  void onMouseMoveSecondary(
      int32_t dx, int32_t dy, deskflow::input::InputOrigin origin = deskflow::input::InputOrigin::LocalPhysical
  );
  void onMouseWheel(
      int32_t xDelta, int32_t yDelta, deskflow::input::InputOrigin origin = deskflow::input::InputOrigin::LocalPhysical
  );
  // add client to list and attach event handlers for client
  bool addClient(BaseClientProxy *);

  // remove client from list and detach event handlers for client
  bool removeClient(BaseClientProxy *);

  // close a client
  void closeClient(BaseClientProxy *, const char *msg);

  // close clients not in \p config
  void closeClients(const ServerConfig &config);

  // close all clients whether they've completed the handshake or not,
  // except the primary client
  void closeAllClients();

  // remove clients from internal state
  void removeActiveClient(BaseClientProxy *);
  void removeOldClient(BaseClientProxy *);

  // force the cursor off of \p client
  void forceLeaveClient(const BaseClientProxy *client);
  [[nodiscard]] bool shouldSuppressMeshBorderSwitch() const;
  [[nodiscard]] bool meshRelayPointerToActive(deskflow::input::InputOrigin origin) const;
  [[nodiscard]] bool meshRelayKeyToActive(deskflow::input::InputOrigin origin) const;
  bool meshConsumeSuppressedPointerUp(ButtonID id, deskflow::input::InputOrigin origin);
  void meshMarkSuppressedPointerDown(ButtonID id);

  // Order suggested by clang

  // the Primary Computer Client
  PrimaryClient *m_primaryClient = nullptr;

  // the client with focus
  BaseClientProxy *m_active = nullptr;

  // current configuration
  ServerConfig *m_config = nullptr;

  // input filter (from m_config);
  InputFilter *m_inputFilter = nullptr;

  // state saved when screen saver activates
  BaseClientProxy *m_activeSaver = nullptr;

  BaseClientProxy *m_switchComputer = nullptr;
  double m_switchWaitDelay = 0.0;
  EventQueueTimer *m_switchWaitTimer = nullptr;

  // delay for double-tap computer switching
  double m_switchTwoTapDelay = 0.0;

  // server computer
  deskflow::Computer *m_computer;

  IEventQueue *m_events = nullptr;
  size_t m_maximumClipboardSize = INT_MAX;
  ClientListener *m_clientListener = nullptr;
  Stopwatch m_switchTwoTapTimer;

  // Name of computer broadcasting the keyboard events
  std::string m_keyboardBroadcastingComputers;

  // all clients (including the primary client) indexed by name
  using ClientList = std::map<std::string, BaseClientProxy *>;
  using ClientSet = std::set<BaseClientProxy *>;
  ClientList m_clients;
  ClientSet m_clientSet;

  // all old connections that we're waiting to hangup
  using OldClients = std::map<BaseClientProxy *, EventQueueTimer *>;
  OldClients m_oldClients;

  deskflow::clipboard::ServerClipboardSlotStore m_clipboardSlots;

  deskflow::input::ForegroundWindowState m_cachedPrimaryForeground{};
  std::chrono::steady_clock::time_point m_cachedPrimaryForegroundAt{};
  std::string m_lastBorderBlockDetail;

  deskflow::clipboard::CapabilityRegistry m_clipboardCapabilities;
  std::unique_ptr<deskflow::clipboard::IClipboardEchoPolicy> m_clipboardEchoPolicy;
  ServerClipboardHost m_clipboardHost;
  deskflow::clipboard::ClipboardOrchestrator m_clipboardOrchestrator;

  std::map<std::string, std::unique_ptr<deskflow::clipboard::transport::ClipboardDataSession>> m_clipboardDataSessions;

  std::unique_ptr<deskflow::platform::IPlatformEventPump> m_platformEventPump;
  std::unique_ptr<deskflow::platform::IPlatformStartupPolicy> m_platformStartupPolicy;

  // used in hello message sent to the client
  NetworkProtocol m_protocol = NetworkProtocol::Barrier;

  // the sequence number of enter messages
  uint32_t m_seqNum = 0;

  // current mouse position (in absolute computer coordinates) on
  // whichever computer is active
  int32_t m_x;
  int32_t m_y;

  // last mouse deltas.  this is needed to smooth out double tap
  // on win32 which reports bogus mouse motion at the edge of
  // the computer when using low level hooks, synthesizing motion
  // in the opposite direction the mouse actually moved.
  int32_t m_xDelta = 0;
  int32_t m_yDelta = 0;
  int32_t m_xDelta2 = 0;
  int32_t m_yDelta2 = 0;

  int32_t m_xSaver;
  int32_t m_ySaver;

  // state for delayed computer switching
  int32_t m_switchWaitX;
  int32_t m_switchWaitY;

  int32_t m_switchTwoTapZone = 3;

  // common state for computer switch tests.  all tests are always
  // trying to reach the same computer in the same direction.
  Direction m_switchDir = Direction::NoDirection;

  bool m_switchTwoTapEngaged = false;
  bool m_switchTwoTapArmed = false;

  // relative mouse move option
  bool m_relativeMoves = false;

  // flag whether or not we have broadcasting enabled and the computers to
  // which we should send broadcasted keys.
  bool m_keyboardBroadcasting = false;

  // computer locking (former scroll lock)
  bool m_lockedToComputer = false;

  bool m_defaultLockToComputerState = false;
  bool m_disableLockToComputer = false;
  bool m_enableClipboard = true;
  bool m_primaryClipboardStale = false;
  EventQueueTimer *m_clipboardSyncTimer = nullptr;
  QElapsedTimer m_sinceMouseActivity;
  QElapsedTimer m_sinceLastComputerSwitch;

  static constexpr qint64 kMouseIdleMs = 50;

  std::unordered_set<KeyButton> m_meshSuppressedKeyButtons;
  std::unordered_set<ButtonID> m_meshSuppressedMouseButtons;

  deskflow::input::ServerBootstrapOptions m_bootstrapOptions;
  deskflow::input::SwitchPolicy m_switchPolicy;
  deskflow::input::InputOwnershipServicePort m_inputOwnershipPort;
  std::array<uint32_t, kClipboardEnd> m_syncedTextSeq{};
  std::array<uint32_t, kClipboardEnd> m_syncedImageSeq{};
  std::array<uint32_t, kClipboardEnd> m_syncedFileSeq{};
  std::string m_clipboardLaneSyncActiveName;

};
