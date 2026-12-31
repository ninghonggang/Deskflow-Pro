/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2025 Deskflow Developers.
 * SPDX-FileCopyrightText: (C) 2012, 2026 Synergy App Ltd
 * SPDX-FileCopyrightText: (C) 2002 Chris Schoeneman
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "server/Server.h"

#include "deskflow/clipboard/transport/ClipboardDataSession.h"
#include "server/ClientProxy1_6.h"
#include "server/ServerClipboardIdleSync.h"

#include "base/IEventQueue.h"
#include "base/Log.h"
#include "deskflow/AppUtil.h"
#include "deskflow/Computer.h"
#include "deskflow/DeskflowException.h"
#include "deskflow/FileClip.h"
#include "deskflow/FileClipboard.h"
#include "deskflow/clipboard/PlatformClipboardModule.h"
#include "deskflow/IClipboard.h"
#include "deskflow/IPlatformComputer.h"
#include "deskflow/OptionTypes.h"
#include "deskflow/PacketStreamFilter.h"
#include "common/Settings.h"
#include "deskflow/ProtocolTypes.h"
#include "deskflow/ipc/CoreIpc.h"
#include "deskflow/ipc/IGuiCoreIpcPort.h"
#include "net/ClientStreamPeerHost.h"
#include "deskflow/mesh/input/MeshInputOwnership.h"
#include "deskflow/clipboard/BarrierClipboardImageSync.h"
#include "deskflow/clipboard/BarrierClipboardTextSync.h"
#include "deskflow/clipboard/ClipboardLaneSlotUpdate.h"
#include "deskflow/input/ForegroundWindowSwitchProbe.h"
#include "deskflow/input/InputOrigin.h"
#include "deskflow/input/InputSwitchHintCodec.h"
#include "common/Settings.h"
#include "common/adapters/PeerEndpointAccess.h"
#include "deskflow/mesh/MeshInboundPeerConnectService.h"
#include "deskflow/pairing/PeerEndpointService.h"
#include "deskflow/mesh/PanicKeyHandler.h"
#include "deskflow/mesh/IMeshHostStateWirePort.h"
#include "deskflow/mesh/IMeshInputSwitchRelayPort.h"
#include "deskflow/mesh/IMeshLayoutRevisionWirePort.h"
#include "deskflow/mesh/HostStateBroadcast.h"
#include "deskflow/mesh/MeshHostStateRegistry.h"
#include "deskflow/mesh/NullHostStateProvider.h"
#include "deskflow/mesh/PanicKeyHandler.h"
#include "deskflow/input/IInputOwnershipPort.h"
#include "deskflow/mesh/input/SwitchCondition.h"

#include <cstring>
#include "net/TCPSocket.h"
#include "server/ClientListener.h"
#include "server/ClientProxy.h"
#include "server/ClientProxyUnknown.h"
#include "server/MeshLayoutRevisionPublisher.h"
#include "server/PrimaryClient.h"
#include "deskflow/clipboard/ClipboardMarshalling.h"
#include "deskflow/platform/ServerPlatformDefaults.h"
#include "server/ServerClipboardHost.h"

#include "deskflow/clipboard/PlatformClipboardEchoPolicy.h"

#include <algorithm>
#include <vector>
#ifdef _WIN32
#include <array>
#endif
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <thread>

using namespace deskflow::server;

namespace {

//! Reports a file transfer failure to the GUI (clipboardFailed = peer,direction,reason).

} // namespace

//
// Server
//

Server::Server(
    ServerConfig &config, PrimaryClient *primaryClient, deskflow::Computer *computer, IEventQueue *events,
    std::unique_ptr<deskflow::platform::IPlatformEventPump> eventPump,
    std::unique_ptr<deskflow::platform::IPlatformStartupPolicy> startupPolicy,
    deskflow::input::ServerBootstrapOptions bootstrapOptions,
    deskflow::input::SwitchPolicy switchPolicy
)
    : m_primaryClient(primaryClient),
      m_active(primaryClient),
      m_config(&config),
      m_inputFilter(config.getInputFilter()),
      m_computer(computer),
      m_events(events),
      m_clipboardEchoPolicy(deskflow::clipboard::makeProcessClipboardEchoPolicy()),
      m_clipboardHost(*this),
      m_clipboardOrchestrator(m_clipboardCapabilities, m_clipboardHost),
      m_platformEventPump(
          eventPump ? std::move(eventPump) : deskflow::platform::createDefaultServerEventPump()
      ),
      m_platformStartupPolicy(
          startupPolicy ? std::move(startupPolicy) : deskflow::platform::createDefaultServerStartupPolicy()
      ),
      m_bootstrapOptions(
          bootstrapOptions.coreServicePort == 0
              ? deskflow::input::loadServerBootstrapOptions()
              : bootstrapOptions
      ),
      m_switchPolicy(std::move(switchPolicy)),
      m_inputOwnershipPort(deskflow::input::makeInputOwnershipPort(
          bootstrapOptions.coreServicePort == 0
              ? deskflow::input::loadServerBootstrapOptions()
              : bootstrapOptions
      ))
{
  // must have a primary client and it must have a canonical name
  assert(m_primaryClient != nullptr);
  assert(config.isComputer(primaryClient->getName()));
  assert(m_computer != nullptr);

  m_clipboardOrchestrator.registry().setLocalPrimaryCapabilities(
      deskflow::clipboard::PlatformClipboardModule::localFileCapabilities()
  );

  deskflow::mesh::defaultConfigurablePanicKeyHandler().configure(
      m_bootstrapOptions.meshPanicKeyId, m_bootstrapOptions.meshPanicPressCount, m_bootstrapOptions.meshPanicWindowMs
  );

  std::string primaryName = getName(primaryClient);

  // clear clipboards
  for (ClipboardID id = 0; id < kClipboardEnd; ++id) {
    auto &clipboard = m_clipboardSlots.slot(id);
    clipboard.m_clipboardOwner = primaryName;
    clipboard.m_barrier.m_seqNum = m_seqNum;
    if (clipboard.m_barrier.m_clipboard.open(0)) {
      clipboard.m_barrier.m_clipboard.empty();
      clipboard.m_barrier.m_clipboard.close();
    }
    clipboard.m_barrier.m_marshalledData = clipboard.m_barrier.m_clipboard.marshall();
    deskflow::clipboard::applyEagerLanesFromClipboard(clipboard, clipboard.m_barrier.m_clipboard);
  }

  // install event handlers
  m_events->addHandler(EventTypes::Timer, this, [this](const auto &) { handleSwitchWaitTimeout(); });
  m_events->addHandler(EventTypes::KeyStateKeyDown, m_inputFilter, [this](const auto &e) { handleKeyDownEvent(e); });
  m_events->addHandler(EventTypes::KeyStateKeyUp, m_inputFilter, [this](const auto &e) { handleKeyUpEvent(e); });
  m_events->addHandler(EventTypes::KeyStateKeyRepeat, m_inputFilter, [this](const auto &e) {
    handleKeyRepeatEvent(e);
  });
  m_events->addHandler(EventTypes::PrimaryComputerButtonDown, m_inputFilter, [this](const auto &e) {
    handleButtonDownEvent(e);
  });
  m_events->addHandler(EventTypes::PrimaryComputerButtonUp, m_inputFilter, [this](const auto &e) {
    handleButtonUpEvent(e);
  });
  m_events->addHandler(
      EventTypes::PrimaryComputerMotionOnPrimary, m_primaryClient->getEventTarget(),
      [this](const auto &e) { handleMotionPrimaryEvent(e); }
  );
  m_events->addHandler(
      EventTypes::PrimaryComputerMotionOnSecondary, m_primaryClient->getEventTarget(),
      [this](const auto &e) { handleMotionSecondaryEvent(e); }
  );
  m_events->addHandler(EventTypes::PrimaryComputerWheel, m_primaryClient->getEventTarget(), [this](const auto &e) {
    handleWheelEvent(e);
  });
  m_events->addHandler(
      EventTypes::PrimaryScreenSaverActivated, m_primaryClient->getEventTarget(),
      [this](const auto &) { onScreensaver(true); }
  );
  m_events->addHandler(
      EventTypes::PrimaryScreenSaverDeactivated, m_primaryClient->getEventTarget(),
      [this](const auto &) { onScreensaver(false); }
  );
  m_events->addHandler(EventTypes::ServerSwitchToComputer, m_inputFilter, [this](const auto &e) {
    handleSwitchToComputerEvent(e);
  });
  m_events->addHandler(EventTypes::ServerSwitchInDirection, m_inputFilter, [this](const auto &e) {
    handleSwitchInDirectionEvent(e);
  });
  m_events->addHandler(EventTypes::ServerToggleComputer, m_inputFilter, [this](const auto &e) {
    handleToggleComputerEvent(e);
  });
  m_events->addHandler(EventTypes::ServerKeyboardBroadcast, m_inputFilter, [this](const auto &e) {
    handleKeyboardBroadcastEvent(e);
  });
  m_events->addHandler(EventTypes::ServerLockCursorToComputer, m_inputFilter, [this](const auto &e) {
    handleLockCursorToComputerEvent(e);
  });
  m_events->addHandler(EventTypes::ServerFileFetchRequest, this, [this](const auto &e) {
    m_clipboardOrchestrator.handleFileFetchRequest(e);
  });
  m_events->addHandler(EventTypes::ServerFileFetchComplete, this, [this](const auto &e) {
    m_clipboardOrchestrator.handleFileFetchComplete(e);
  });
  m_events->addHandler(EventTypes::PrimaryComputerFakeInputBegin, m_inputFilter, [this](const auto &) {
    m_primaryClient->fakeInputBegin();
  });
  m_events->addHandler(EventTypes::PrimaryComputerFakeInputEnd, m_inputFilter, [this](const auto &) {
    m_primaryClient->fakeInputEnd();
  });

  // add connection
  addClient(m_primaryClient);

  // set initial configuration
  setConfig(config);

  m_platformStartupPolicy->onServerConstructed(m_inputFilter, m_primaryClient);
  // Determine if scroll lock is already set. If so, lock the cursor to the
  // primary computer (unless the user has disabled lock to computer in config)
  if (!m_disableLockToComputer && (m_primaryClient->getToggleMask() & KeyModifierScrollLock)) {
    LOG_INFO("scroll lock is on, locking cursor to computer");
    m_lockedToComputer = true;
  } else if (m_defaultLockToComputerState) {
    LOG_INFO("default computer lock is on, locking cursor to computer");
    m_lockedToComputer = true;
  }
}

Server::~Server()
{
  // remove event handlers and timers
  using enum EventTypes;
  m_events->removeHandler(KeyStateKeyDown, m_inputFilter);
  m_events->removeHandler(KeyStateKeyUp, m_inputFilter);
  m_events->removeHandler(KeyStateKeyRepeat, m_inputFilter);
  m_events->removeHandler(PrimaryComputerButtonDown, m_inputFilter);
  m_events->removeHandler(PrimaryComputerButtonUp, m_inputFilter);
  m_events->removeHandler(PrimaryComputerMotionOnPrimary, m_primaryClient->getEventTarget());
  m_events->removeHandler(PrimaryComputerMotionOnSecondary, m_primaryClient->getEventTarget());
  m_events->removeHandler(PrimaryComputerWheel, m_primaryClient->getEventTarget());
  m_events->removeHandler(PrimaryScreenSaverActivated, m_primaryClient->getEventTarget());
  m_events->removeHandler(PrimaryScreenSaverDeactivated, m_primaryClient->getEventTarget());
  m_events->removeHandler(PrimaryComputerFakeInputBegin, m_inputFilter);
  m_events->removeHandler(PrimaryComputerFakeInputEnd, m_inputFilter);
  m_events->removeHandler(Timer, this);
  stopSwitch();
  m_clipboardOrchestrator.shutdownTransfer();
  m_primaryClient->clearFilePromise();
  if (m_clipboardSyncTimer != nullptr) {
    m_events->removeHandler(Timer, m_clipboardSyncTimer);
    m_events->deleteTimer(m_clipboardSyncTimer);
  }

  try {
    // force immediate disconnection of secondary clients
    disconnect();
  } catch (std::exception &e) { // NOSONAR
    LOG_ERR("failed to disconnect: %s", e.what());
  }

  for (auto index = m_oldClients.begin(); index != m_oldClients.end(); ++index) {
    BaseClientProxy *client = index->first;
    m_events->deleteTimer(index->second);
    m_events->removeHandler(Timer, client);
    m_events->removeHandler(ClientProxyDisconnected, client);
    delete client;
  }

  m_platformStartupPolicy->onServerDestroying(m_inputFilter, m_primaryClient);
  removeClient(m_primaryClient);
}

size_t Server::getMaximumClipboardSizeBytes() const
{
  return m_maximumClipboardSize * 1024;
}

void Server::dropClipboardDataSession(
    const std::string &peerName, const deskflow::clipboard::transport::ClipboardDataSession *session
)
{
  const auto it = m_clipboardDataSessions.find(peerName);
  if (it == m_clipboardDataSessions.end() || it->second.get() != session) {
    return;
  }
  m_clipboardDataSessions.erase(it);
  LOG_DEBUG("clipboard data: dropped session for \"%s\"", peerName.c_str());
}

deskflow::clipboard::IClipboardEchoPolicy &Server::clipboardEchoPolicy()
{
  return *m_clipboardEchoPolicy;
}

const deskflow::clipboard::IClipboardEchoPolicy &Server::clipboardEchoPolicy() const
{
  return *m_clipboardEchoPolicy;
}

std::unique_ptr<deskflow::clipboard::transport::ClipboardDataSession> Server::adoptClipboardDataSession(
    std::string peerName, std::unique_ptr<deskflow::clipboard::transport::ClipboardDataSession> session
)
{
  if (session == nullptr || peerName.empty()) {
    return session;
  }
  const auto clientIt = m_clients.find(peerName);
  if (clientIt == m_clients.end()) {
    LOG_WARN("clipboard data: no control client \"%s\" for data session", peerName.c_str());
    return session;
  }

  session->setMaxReceiveBytes(getMaximumClipboardSizeBytes());
  deskflow::clipboard::transport::ClipboardDataSession *sessionRaw = session.get();
  const std::string peerKey = peerName;
  session->setOnClosed([this, peerKey, sessionRaw]() { dropClipboardDataSession(peerKey, sessionRaw); });

  BaseClientProxy *proxy = clientIt->second;
  session->setOnClipboardReceived([proxy](ClipboardID id, uint32_t seq, std::string payload) {
    auto *client16 = dynamic_cast<ClientProxy1_6 *>(proxy);
    if (client16 == nullptr) {
      return;
    }
    client16->onClipboardPayloadFromDataChannel(id, seq, std::move(payload));
  });

  m_clipboardDataSessions.erase(peerName);
  m_clipboardDataSessions.emplace(peerName, std::move(session));
  LOG_INFO("clipboard data: linked data session for \"%s\"", peerName.c_str());
  if (const auto clientIt = m_clients.find(peerName); clientIt != m_clients.end()) {
    if (auto *client16 = dynamic_cast<ClientProxy1_6 *>(clientIt->second)) {
      client16->retryPendingClipboardDataFetch();
    }
  }
  return nullptr;
}

deskflow::clipboard::transport::ClipboardDataSession *Server::clipboardDataSessionFor(const std::string &peerName)
{
  const auto it = m_clipboardDataSessions.find(peerName);
  return it != m_clipboardDataSessions.end() ? it->second.get() : nullptr;
}

bool Server::setConfig(const ServerConfig &config)
{
  // refuse configuration if it doesn't include the primary computer
  if (!config.isComputer(m_primaryClient->getName())) {
    return false;
  }

  // close clients that are connected but being dropped from the
  // configuration.
  closeClients(config);

  // cut over
  processOptions();

  // add ScrollLock as a hotkey to lock to the computer.  this was a
  // built-in feature in earlier releases and is now supported via
  // the user configurable hotkey mechanism.  if the user has already
  // registered ScrollLock for something else then that will win but
  // we will unfortunately generate a warning.  if the user has
  // configured a LockCursorToComputerAction then we don't add
  // ScrollLock as a hotkey.
  if (!m_disableLockToComputer && !m_config->hasLockToComputerAction()) {
    IPlatformComputer::KeyInfo *key = IPlatformComputer::KeyInfo::alloc(kKeyScrollLock, 0, 0, 0);
    InputFilter::Rule rule(new InputFilter::KeystrokeCondition(m_events, key));
    rule.adoptAction(new InputFilter::LockCursorToComputerAction(m_events), true);
    m_inputFilter->addFilterRule(rule);
  }

  // tell primary computer about reconfiguration
  m_primaryClient->reconfigure(getActivePrimarySides());

  // tell all (connected) clients about current options
  for (ClientList::const_iterator index = m_clients.begin(); index != m_clients.end(); ++index) {
    BaseClientProxy *client = index->second;
    sendOptions(client);
  }

  return true;
}

void Server::adoptClient(BaseClientProxy *client)
{
  assert(client != nullptr);

  // watch for client disconnection
  m_events->addHandler(EventTypes::ClientProxyDisconnected, client, [this, client](const auto &) {
    handleClientDisconnected(client);
  });

  // name must be in our configuration
  if (!m_config->isComputer(client->getName())) {
    LOG_WARN("unrecognised client name \"%s\", check server config", client->getName().c_str());
    deskflow::ipc::guiCoreIpcPort().sendUnrecognisedClient(QString::fromStdString(client->getName()));
    closeClient(client, kMsgEUnknown);
    return;
  }

  const std::string meshStableId = client->meshHostStableId();
  if (!meshStableId.empty()) {
    for (auto it = m_clients.begin(); it != m_clients.end(); ++it) {
      if (it->second == client) {
        continue;
      }
      if (it->second->meshHostStableId() == meshStableId) {
        LOG_WARN("replacing stale mesh peer stableId \"%s\" (was \"%s\")", meshStableId.c_str(), it->first.c_str());
        closeClient(it->second, kMsgEUnknown);
        break;
      }
    }
  }

  // add client to client list (replace stale socket for same screen name — symmetric mesh outbound)
  if (!addClient(client)) {
    const std::string name = getName(client);
    const auto existing = m_clients.find(name);
    if (existing != m_clients.end()) {
      LOG_WARN("replacing stale client connection for \"%s\"", name.c_str());
      closeClient(existing->second, kMsgEUnknown);
      if (!addClient(client)) {
        LOG_WARN("failed to adopt client \"%s\" after replacing stale connection", name.c_str());
        closeClient(client, kMsgEBusy);
        return;
      }
    } else {
      LOG_WARN("a client with name \"%s\" is already connected", name.c_str());
      closeClient(client, kMsgEBusy);
      return;
    }
  }
  LOG_DEBUG("client \"%s\" has connected", getName(client).c_str());
  const std::string inboundPeerHost = peerIpv4FromClientStream(client->getStream());
  const QString peerScreen = QString::fromStdString(getName(client));
  if (const auto roam = deskflow::mesh::applyInboundMeshPeerConnect(
          deskflow::common::adapters::peerEndpointService(), peerScreen, meshStableId, inboundPeerHost,
          m_bootstrapOptions.coreServicePort
      )) {
    deskflow::ipc::guiCoreIpcPort().sendMeshPeerEndpoint(roam->peerScreen, roam->inboundHost, roam->servicePort);
    LOG_INFO(
        "mesh ROAM: inbound peer %s at %s (GUI dial-back)", qPrintable(roam->peerScreen),
        qPrintable(roam->inboundHost)
    );
  }
  deskflow::ipc::guiCoreIpcPort().sendConnectionState(deskflow::core::ConnectionState::Connected);
  sendConnectedClientsIpc();

  // Finish handshake (DSOP) before mesh DLRV so legacy clients do not abort in parseHandshakeMessage.
  sendOptions(client);
  deskflow::mesh::meshLayoutRevisionWirePort().publishRevisionToPeer(
      client, QString::fromStdString(getName(client))
  );

  // activate computer saver on new client if active on the primary computer
  if (m_activeSaver != nullptr) {
    client->screensaver(true);
  }

  // send notification
  auto *info = new Server::ComputerConnectedInfo(getName(client));
  m_events->addEvent(Event(EventTypes::ServerConnected, m_primaryClient->getEventTarget(), info));
}

void Server::disconnect()
{
  // close all secondary clients
  if (m_clients.size() > 1 || !m_oldClients.empty()) {
    Config emptyConfig(m_events);
    closeClients(emptyConfig);
  } else {
    m_events->addEvent(Event(EventTypes::ServerDisconnected, this));
  }
}

std::string Server::protocolString() const
{
  if (m_protocol == NetworkProtocol::Unknown)
    throw InvalidProtocolException();
  return networkProtocolToName(m_protocol).toStdString();
}

uint32_t Server::getNumClients() const
{
  return (int32_t)m_clients.size();
}

void Server::getClients(std::vector<std::string> &list) const
{
  list.clear();
  for (auto index = m_clients.begin(); index != m_clients.end(); ++index) {
    list.push_back(index->first);
  }
}

void Server::sendConnectedClientsIpc() const
{
  const auto primaryName = getName(m_primaryClient);
  QStringList clientList;
  for (const auto &[name, _] : m_clients) {
    if (name != primaryName) {
      clientList.append(QString::fromStdString(name));
    }
  }
  deskflow::ipc::guiCoreIpcPort().sendConnectedClients(clientList);
}

std::string Server::getName(const BaseClientProxy *client) const
{
  std::string name = m_config->getCanonicalName(client->getName());
  if (name.empty()) {
    name = client->getName();
  }
  return name;
}

uint32_t Server::getActivePrimarySides() const
{
  using enum DirectionMask;
  using enum Direction;
  uint32_t sides = 0;
  if (!isLockedToComputerServer()) {
    if (hasAnyNeighbor(m_primaryClient, Left)) {
      sides |= static_cast<int>(LeftMask);
    }
    if (hasAnyNeighbor(m_primaryClient, Right)) {
      sides |= static_cast<int>(RightMask);
    }
    if (hasAnyNeighbor(m_primaryClient, Top)) {
      sides |= static_cast<int>(TopMask);
    }
    if (hasAnyNeighbor(m_primaryClient, Bottom)) {
      sides |= static_cast<int>(BottomMask);
    }
  }
  return sides;
}

bool Server::isLockedToComputerServer() const
{
  // locked if scroll-lock is toggled on
  return m_lockedToComputer;
}

bool Server::isLockedToComputer() const
{
  if (m_disableLockToComputer) {
    return false;
  }

  // locked if we say we're locked
  if (isLockedToComputerServer()) {
    if (!m_defaultLockToComputerState) {
      LOG_INFO("cursor is locked to computer, check scroll lock key");
    }
    return true;
  }

  // locked if primary says we're locked
  if (m_primaryClient->isLockedToComputer()) {
    return true;
  }

  // not locked
  return false;
}

int32_t Server::getJumpZoneSize(const BaseClientProxy *client) const
{
  (void)client;
  // Jump-zone width is defined per primary; remote proxies have no hook zone API.
  // Using 0 for clients broke sanitizeEnterPosition on Mac→Win (lands on shared edge → ping-pong).
  if (m_primaryClient != nullptr) {
    return m_primaryClient->getJumpZoneSize();
  }
  return 0;
}

void Server::switchComputer(BaseClientProxy *dst, int32_t x, int32_t y, bool forScreensaver)
{
  assert(dst != nullptr);
  m_lastBorderBlockDetail.clear();

  int32_t dx;
  int32_t dy;
  int32_t dw;
  int32_t dh;
  dst->getShape(dx, dy, dw, dh);

  // any of these conditions seem to trigger when the portal permission dialog
  // is visible on wayland. this was previously an assert, but that's pretty
  // annoying since it makes the mouse unusable on the server and you'll have to
  // ssh into your machine to kill it. better to just log a warning.
  if (x < dx) {
    LOG_WARN(
        "on switch, x (%d) is less than the left boundary dx (%d)", //
        x, dx
    );
  }
  if (y < dy) {
    LOG_WARN(
        "on switch, y (%d) is less than the top boundary dy (%d)", //
        y, dy
    );
  }
  if (x >= dx + dw) {
    LOG_WARN(
        "on switch, x (%d) exceeds the right boundary (dx + width = %d)", //
        x, dx + dw
    );
  }
  if (y >= dy + dh) {
    LOG_WARN(
        "on switch, y (%d) exceeds the bottom boundary (dy + height = %d)", //
        y, dy + dh
    );
  }

  assert(m_active != nullptr);

  LOG_INFO("switch from \"%s\" to \"%s\" at %d,%d", getName(m_active).c_str(), getName(dst).c_str(), x, y);

  // stop waiting to switch
  stopSwitch();

  // record new position
  m_x = x;
  m_y = y;
  m_xDelta = 0;
  m_yDelta = 0;
  m_xDelta2 = 0;
  m_yDelta2 = 0;

  // wrapping means leaving the active computer and entering it again.
  // since that's a waste of time we skip that and just warp the
  // mouse.
  if (m_active != dst) {
    if (m_enableClipboard) {
      m_active->finishClipboardTransfers();
    }
    // leave active computer
    if (!m_active->leave()) {
      // cannot leave computer
      LOG_WARN("can't leave computer");
      return;
    }

    if (m_active == m_primaryClient) {
      m_primaryClipboardStale = true;
    }

    if (dst != m_primaryClient) {
      const std::string secureInputApplication = m_primaryClient->getSecureInputApp();
      if (!secureInputApplication.empty()) {
        m_primaryClient->secureInputNotification(secureInputApplication);
        dst->secureInputNotification(secureInputApplication);
      }
    }

    // cut over
    m_active = dst;
    m_sinceLastComputerSwitch.start();

    int32_t enterX = x;
    int32_t enterY = y;
    sanitizeEnterPosition(dst, enterX, enterY);
    int32_t edx = 0;
    int32_t edy = 0;
    int32_t edw = 0;
    int32_t edh = 0;
    dst->getShape(edx, edy, edw, edh);
    deskflow::input::IInputOwnershipPort::nudgeCursorOffJumpZone(
        edx, edy, edw, edh, getJumpZoneSize(dst), enterX, enterY
    );
    m_x = enterX;
    m_y = enterY;

    // increment enter sequence number
    ++m_seqNum;

    // enter new computer
    m_active->enter(enterX, enterY, m_seqNum, m_primaryClient->getToggleMask(), forScreensaver);

    if (m_enableClipboard) {
      syncClipboardsWhenMouseIdle();
    }

    auto *info = new Server::SwitchToComputerInfo(m_active->getName());
    m_events->addEvent(Event(EventTypes::ServerComputerSwitched, this, info));
  } else {
    m_active->mouseMove(x, y);
  }
}

void Server::jumpToComputer(BaseClientProxy *newComputer)
{
  assert(newComputer != nullptr);

  if (!deskflow::mesh::defaultHostStateProvider().acceptsRemoteInput()) {
    LOG_VERBOSE("mesh host state: remote input blocked; ignoring jump to \"%s\"", getName(newComputer).c_str());
    return;
  }

  // record the current cursor position on the active computer
  m_active->setJumpCursorPos(m_x, m_y);

  // get the last cursor position on the target computer
  int32_t x;
  int32_t y;
  newComputer->getJumpCursorPos(x, y);

  switchComputer(newComputer, x, y, false);
}

float Server::mapToFraction(const BaseClientProxy *client, Direction dir, int32_t x, int32_t y) const
{
  int32_t sx;
  int32_t sy;
  int32_t sw;
  int32_t sh;
  client->getShape(sx, sy, sw, sh);
  switch (dir) {
    using enum Direction;
  case Left:
  case Right:
    return (y - sy + 0.5f) / static_cast<float>(sh);

  case Top:
  case Bottom:
    return (x - sx + 0.5f) / static_cast<float>(sw);

  case NoDirection:
    assert(0 && "bad direction");
    break;
  }
  return 0.0f;
}

void Server::mapToPixel(const BaseClientProxy *client, Direction dir, float f, int32_t &x, int32_t &y) const
{
  int32_t sx;
  int32_t sy;
  int32_t sw;
  int32_t sh;
  client->getShape(sx, sy, sw, sh);
  switch (dir) {
    using enum Direction;
  case Left:
  case Right:
    y = static_cast<int32_t>(f * sh) + sy;
    break;

  case Top:
  case Bottom:
    x = static_cast<int32_t>(f * sw) + sx;
    break;

  case NoDirection:
    assert(0 && "bad direction");
    break;
  }
}

bool Server::hasAnyNeighbor(const BaseClientProxy *client, Direction dir) const
{
  assert(client != nullptr);

  return m_config->hasNeighbor(getName(client), dir);
}

BaseClientProxy *Server::getNeighbor(const BaseClientProxy *src, Direction dir, int32_t &x, int32_t &y) const
{
  // note -- must be locked on entry

  assert(src != nullptr);

  // get source computer name
  std::string srcName = getName(src);
  assert(!srcName.empty());
  LOG_VERBOSE("find neighbor on %s of \"%s\"", Config::dirName(dir), srcName.c_str());

  // convert position to fraction
  float t = mapToFraction(src, dir, x, y);

  // search for the closest neighbor that exists in direction dir
  float tTmp;
  for (;;) {
    std::string dstName(m_config->getNeighbor(srcName, dir, t, &tTmp));

    // if nothing in that direction then return nullptr. if the
    // destination is the source then we can make no more
    // progress in this direction.  since we haven't found a
    // connected neighbor we return nullptr.
    if (dstName.empty()) {
      LOG_VERBOSE("no neighbor on %s of \"%s\"", Config::dirName(dir), srcName.c_str());
      return nullptr;
    }

    // look up neighbor cell.  if the computer is connected and
    // ready then we can stop.
    if (ClientList::const_iterator index = m_clients.find(dstName); index != m_clients.end()) {
      LOG_VERBOSE("\"%s\" is on %s of \"%s\" at %f", dstName.c_str(), Config::dirName(dir), srcName.c_str(), t);
      mapToPixel(index->second, dir, tTmp, x, y);
      return index->second;
    }

    // skip over unconnected computer
    LOG_VERBOSE("ignored \"%s\" on %s of \"%s\"", dstName.c_str(), Config::dirName(dir), srcName.c_str());
    srcName = dstName;

    // use position on skipped computer
    t = tTmp;
  }
}

BaseClientProxy *Server::mapToNeighbor(BaseClientProxy *src, Direction srcSide, int32_t &x, int32_t &y) const
{
  // note -- must be locked on entry

  assert(src != nullptr);

  // get the first neighbor
  BaseClientProxy *dst = getNeighbor(src, srcSide, x, y);
  if (dst == nullptr) {
    return nullptr;
  }

  // get the source computer's size
  int32_t dx;
  int32_t dy;
  int32_t dw;
  int32_t dh;
  BaseClientProxy *lastGoodComputer = src;
  lastGoodComputer->getShape(dx, dy, dw, dh);

  // find destination computer, adjusting x or y (but not both).  the
  // searches are done in a sort of canonical computer space where
  // the upper-left corner is 0,0 for each computer.  we adjust from
  // actual to canonical position on entry to and from canonical to
  // actual on exit from the search.
  switch (srcSide) {
    using enum Direction;
  case Left:
    x -= dx;
    while (dst != nullptr) {
      lastGoodComputer = dst;
      lastGoodComputer->getShape(dx, dy, dw, dh);
      x += dw;
      if (x >= 0) {
        break;
      }
      LOG_VERBOSE("skipping over computer %s", getName(dst).c_str());
      dst = getNeighbor(lastGoodComputer, srcSide, x, y);
    }
    assert(lastGoodComputer != nullptr);
    x += dx;
    break;

  case Right:
    x -= dx;
    while (dst != nullptr) {
      x -= dw;
      lastGoodComputer = dst;
      lastGoodComputer->getShape(dx, dy, dw, dh);
      if (x < dw) {
        break;
      }
      LOG_VERBOSE("skipping over computer %s", getName(dst).c_str());
      dst = getNeighbor(lastGoodComputer, srcSide, x, y);
    }
    assert(lastGoodComputer != nullptr);
    x += dx;
    break;

  case Top:
    y -= dy;
    while (dst != nullptr) {
      lastGoodComputer = dst;
      lastGoodComputer->getShape(dx, dy, dw, dh);
      y += dh;
      if (y >= 0) {
        break;
      }
      LOG_VERBOSE("skipping over computer %s", getName(dst).c_str());
      dst = getNeighbor(lastGoodComputer, srcSide, x, y);
    }
    assert(lastGoodComputer != nullptr);
    y += dy;
    break;

  case Bottom:
    y -= dy;
    while (dst != nullptr) {
      y -= dh;
      lastGoodComputer = dst;
      lastGoodComputer->getShape(dx, dy, dw, dh);
      if (y < dh) {
        break;
      }
      LOG_VERBOSE("skipping over computer %s", getName(dst).c_str());
      dst = getNeighbor(lastGoodComputer, srcSide, x, y);
    }
    assert(lastGoodComputer != nullptr);
    y += dy;
    break;

  case NoDirection:
    assert(0 && "bad direction");
    return nullptr;
  }

  // save destination computer
  assert(lastGoodComputer != nullptr);
  dst = lastGoodComputer;

  // Move the cursor in far enough that it is not still in the border jump
  // zone on the destination screen. Without this, a remote client (e.g.
  // Windows in symmetric mesh) can land on its shared edge and switch
  // straight back within one event — Mac→Win ping-pong.
  sanitizeEnterPosition(dst, x, y);

  return dst;
}

void Server::sanitizeEnterPosition(const BaseClientProxy *dst, int32_t &x, int32_t &y) const
{
  if (dst == nullptr) {
    return;
  }

  const std::string dstName(getName(dst));
  int32_t dx;
  int32_t dy;
  int32_t dw;
  int32_t dh;
  dst->getShape(dx, dy, dw, dh);
  const int32_t z = getJumpZoneSize(dst);
  const int32_t inset = z + 3;

  using enum Direction;
  // Always clear the shared-edge band when a neighbor exists (not only when already inside z).
  if (!m_config->getNeighbor(dstName, Left, mapToFraction(dst, Left, x, y), nullptr).empty()) {
    x = std::max(x, dx + inset);
  }
  if (!m_config->getNeighbor(dstName, Right, mapToFraction(dst, Right, x, y), nullptr).empty()) {
    x = std::min(x, dx + dw - 1 - inset);
  }
  if (!m_config->getNeighbor(dstName, Top, mapToFraction(dst, Top, x, y), nullptr).empty()) {
    y = std::max(y, dy + inset);
  }
  if (!m_config->getNeighbor(dstName, Bottom, mapToFraction(dst, Bottom, x, y), nullptr).empty()) {
    y = std::min(y, dy + dh - 1 - inset);
  }
}

void Server::avoidJumpZone(const BaseClientProxy *dst, Direction dir, int32_t &x, int32_t &y) const
{
  if (dst == nullptr) {
    return;
  }

  const std::string dstName(getName(dst));
  int32_t dx;
  int32_t dy;
  int32_t dw;
  int32_t dh;
  dst->getShape(dx, dy, dw, dh);
  float t = mapToFraction(dst, dir, x, y);
  int32_t z = getJumpZoneSize(dst);

  // move in far enough to avoid the jump zone.  if entering a side
  // that doesn't have a neighbor (i.e. an asymmetrical side) then we
  // don't need to move inwards because that side can't provoke a jump.
  switch (dir) {
    using enum Direction;
  case Left:
    if (!m_config->getNeighbor(dstName, Right, t, nullptr).empty() && x > dx + dw - 1 - z)
      x = dx + dw - 1 - z;
    break;

  case Right:
    if (!m_config->getNeighbor(dstName, Left, t, nullptr).empty() && x < dx + z)
      x = dx + z;
    break;

  case Top:
    if (!m_config->getNeighbor(dstName, Bottom, t, nullptr).empty() && y > dy + dh - 1 - z)
      y = dy + dh - 1 - z;
    break;

  case Bottom:
    if (!m_config->getNeighbor(dstName, Top, t, nullptr).empty() && y < dy + z)
      y = dy + z;
    break;

  case NoDirection:
    assert(0 && "bad direction");
  }
}

void Server::refreshCachedPrimaryForeground()
{
  using clock = std::chrono::steady_clock;
  const auto now = clock::now();
  if (m_active != m_primaryClient) {
    m_cachedPrimaryForeground = {};
    return;
  }
  if (now - m_cachedPrimaryForegroundAt < std::chrono::milliseconds(150)) {
    return;
  }
  deskflow::input::probeLocalForegroundForSwitch(m_cachedPrimaryForeground);
  m_cachedPrimaryForegroundAt = now;
}

bool Server::isSwitchOkay(
    BaseClientProxy *newComputer, Direction dir, int32_t x, int32_t y, int32_t xActive, int32_t yActive
)
{
  LOG_VERBOSE("try to leave \"%s\" on %s", getName(m_active).c_str(), Config::dirName(dir));

  // is there a neighbor?
  if (newComputer == nullptr) {
    // there's no neighbor.  we don't want to switch and we don't
    // want to try to switch later.
    LOG_VERBOSE("no neighbor %s", Config::dirName(dir));
    stopSwitch();
    return false;
  }

  // should we switch or not?
  bool preventSwitch = false;
  bool allowSwitch = false;

  // note if the switch direction has changed.  save the new
  // direction and computer if so.
  bool isNewDirection = (dir != m_switchDir);
  if (isNewDirection || m_switchComputer == nullptr) {
    m_switchDir = dir;
    m_switchComputer = newComputer;
  }

  // is this a double tap and do we care?
  if (!allowSwitch && m_switchTwoTapDelay > 0.0) {
    if (isNewDirection || !isSwitchTwoTapStarted() || !shouldSwitchTwoTap()) {
      // tapping a different or new edge or second tap not
      // fast enough.  prepare for second tap.
      preventSwitch = true;
      startSwitchTwoTap();
    } else {
      // got second tap
      allowSwitch = true;
    }
  }

  // if waiting before a switch then prepare to switch later
  if (!allowSwitch && m_switchWaitDelay > 0.0) {
    if (isNewDirection || !isSwitchWaitStarted()) {
      startSwitchWait(x, y);
    }
    preventSwitch = true;
  }

  deskflow::mesh::input::SwitchEvaluationContext switchCtx;
  switchCtx.lockedToComputer = isLockedToComputer();
  switchCtx.preventSwitchWhenFullScreen = m_bootstrapOptions.switchBlockFullscreen;
  switchCtx.preventSwitchWhenMaximized = m_bootstrapOptions.switchBlockMaximized;
  refreshCachedPrimaryForeground();
  if (m_active == m_primaryClient) {
    switchCtx.activeAppFullScreen = m_cachedPrimaryForeground.fullScreen;
    switchCtx.activeAppMaximized = m_cachedPrimaryForeground.maximized;
  }
  const Config::ScreenOptions *options = m_config->getOptions(getName(m_active));
  if (options == nullptr || !options->contains(kOptionComputerSwitchCorners)) {
    options = m_config->getOptions("");
  }
  if (options != nullptr && options->contains(kOptionComputerSwitchCorners)) {
    Config::ScreenOptions::const_iterator i = options->find(kOptionComputerSwitchCorners);
    switchCtx.cornerMask = static_cast<uint32_t>(i->second);
    i = options->find(kOptionComputerSwitchCornerSize);
    if (i != options->end()) {
      switchCtx.cornerSize = i->second;
    }
    switchCtx.activeCornerBits = getCorner(m_active, xActive, yActive, switchCtx.cornerSize);
  }
  if (!preventSwitch) {
    const auto decision = m_switchPolicy.evaluate(switchCtx);
    if (!decision.allowed) {
      if (decision.blockReason != nullptr && std::strcmp(decision.blockReason, "locked-to-computer") == 0) {
        LOG_VERBOSE("locked to computer");
      } else {
        LOG_VERBOSE("locked in corner");
      }
      preventSwitch = true;
      stopSwitch();
    }
  }

  return !preventSwitch;
}

void Server::noSwitch(int32_t x, int32_t y)
{
  armSwitchTwoTap(x, y);
  stopSwitchWait();
}

void Server::stopSwitch()
{
  if (m_switchComputer != nullptr) {
    m_switchComputer = nullptr;
    m_switchDir = Direction::NoDirection;
    stopSwitchTwoTap();
    stopSwitchWait();
  }
}

void Server::startSwitchTwoTap()
{
  m_switchTwoTapEngaged = true;
  m_switchTwoTapArmed = false;
  m_switchTwoTapTimer.reset();
  LOG_VERBOSE("waiting for second tap");
}

void Server::armSwitchTwoTap(int32_t x, int32_t y)
{
  if (m_switchTwoTapEngaged) {
    if (m_switchTwoTapTimer.getTime() > m_switchTwoTapDelay) {
      // second tap took too long.  disengage.
      stopSwitchTwoTap();
    } else if (!m_switchTwoTapArmed) {
      // still time for a double tap.  see if we left the tap
      // zone and, if so, arm the two tap.
      int32_t ax;
      int32_t ay;
      int32_t aw;
      int32_t ah;
      m_active->getShape(ax, ay, aw, ah);
      int32_t tapZone = m_primaryClient->getJumpZoneSize();
      if (tapZone < m_switchTwoTapZone) {
        tapZone = m_switchTwoTapZone;
      }
      if (x >= ax + tapZone && x < ax + aw - tapZone && y >= ay + tapZone && y < ay + ah - tapZone) {
        // win32 can generate bogus mouse events that appear to
        // move in the opposite direction that the mouse actually
        // moved.  try to ignore that crap here.
        switch (m_switchDir) {
          using enum Direction;
        case Left:
          m_switchTwoTapArmed = (m_xDelta > 0 && m_xDelta2 > 0);
          break;

        case Right:
          m_switchTwoTapArmed = (m_xDelta < 0 && m_xDelta2 < 0);
          break;

        case Top:
          m_switchTwoTapArmed = (m_yDelta > 0 && m_yDelta2 > 0);
          break;

        case Bottom:
          m_switchTwoTapArmed = (m_yDelta < 0 && m_yDelta2 < 0);
          break;

        default:
          break;
        }
      }
    }
  }
}

void Server::stopSwitchTwoTap()
{
  m_switchTwoTapEngaged = false;
  m_switchTwoTapArmed = false;
}

bool Server::isSwitchTwoTapStarted() const
{
  return m_switchTwoTapEngaged;
}

bool Server::shouldSwitchTwoTap() const
{
  // this is the second tap if two-tap is armed and this tap
  // came fast enough
  return (m_switchTwoTapArmed && m_switchTwoTapTimer.getTime() <= m_switchTwoTapDelay);
}

void Server::startSwitchWait(int32_t x, int32_t y)
{
  stopSwitchWait();
  m_switchWaitX = x;
  m_switchWaitY = y;
  m_switchWaitTimer = m_events->newOneShotTimer(m_switchWaitDelay, this);
  LOG_VERBOSE("waiting to switch");
}

void Server::stopSwitchWait()
{
  if (m_switchWaitTimer != nullptr) {
    m_events->deleteTimer(m_switchWaitTimer);
    m_switchWaitTimer = nullptr;
  }
}

bool Server::isSwitchWaitStarted() const
{
  return (m_switchWaitTimer != nullptr);
}

uint32_t Server::getCorner(const BaseClientProxy *client, int32_t x, int32_t y, int32_t size) const
{
  assert(client != nullptr);

  // get client computer shape
  int32_t ax;
  int32_t ay;
  int32_t aw;
  int32_t ah;
  client->getShape(ax, ay, aw, ah);

  // check for x,y on the left or right
  int32_t xSide;
  if (x <= ax) {
    xSide = -1;
  } else if (x >= ax + aw - 1) {
    xSide = 1;
  } else {
    xSide = 0;
  }

  // check for x,y on the top or bottom
  int32_t ySide;
  if (y <= ay) {
    ySide = -1;
  } else if (y >= ay + ah - 1) {
    ySide = 1;
  } else {
    ySide = 0;
  }

  // if against the left or right then check if y is within size
  if (xSide != 0) {
    if (y < ay + size) {
      return (xSide < 0) ? s_topLeftCornerMask : s_topRightCornerMask;
    } else if (y >= ay + ah - size) {
      return (xSide < 0) ? s_bottomLeftCornerMask : s_bottomRightCornerMask;
    }
  }

  // if against the left or right then check if y is within size
  if (ySide != 0) {
    if (x < ax + size) {
      return (ySide < 0) ? s_topLeftCornerMask : s_bottomLeftCornerMask;
    } else if (x >= ax + aw - size) {
      return (ySide < 0) ? s_topRightCornerMask : s_bottomRightCornerMask;
    }
  }

  return s_noCornerMask;
}

void Server::stopRelativeMoves()
{
  if (m_relativeMoves && m_active != m_primaryClient) {
    // warp to the center of the active client so we know where we are
    int32_t ax;
    int32_t ay;
    int32_t aw;
    int32_t ah;
    m_active->getShape(ax, ay, aw, ah);
    m_x = ax + (aw >> 1);
    m_y = ay + (ah >> 1);
    m_xDelta = 0;
    m_yDelta = 0;
    m_xDelta2 = 0;
    m_yDelta2 = 0;
    LOG_VERBOSE("synchronize move on %s by %d,%d", getName(m_active).c_str(), m_x, m_y);
    m_active->mouseMove(m_x, m_y);
  }
}

void Server::sendOptions(BaseClientProxy *client) const
{
  OptionsList optionsList;

  // look up options for client
  const Config::ScreenOptions *options = m_config->getOptions(getName(client));
  if (options != nullptr) {
    // convert options to a more convenient form for sending
    optionsList.reserve(2 * options->size());
    for (auto [optionId, optionValue] : *options) {
      optionsList.push_back(optionId);
      optionsList.push_back(static_cast<uint32_t>(optionValue));
    }
  }

  // look up global options
  options = m_config->getOptions("");
  if (options != nullptr) {
    // convert options to a more convenient form for sending
    optionsList.reserve(optionsList.size() + 2 * options->size());
    for (auto [optionId, optionValue] : *options) {
      optionsList.push_back(optionId);
      optionsList.push_back(static_cast<uint32_t>(optionValue));
    }
  }

  // send the options
  client->resetOptions();
  client->setOptions(optionsList);
}

void Server::processOptions()
{
  const Config::ScreenOptions *options = m_config->getOptions("");
  if (options == nullptr) {
    return;
  }

  bool newRelativeMoves = m_relativeMoves;
  for (auto [optionId, optionValue] : *options) {
    const OptionID id = optionId;
    const OptionValue value = optionValue;
    if (id == kOptionComputerSwitchDelay) {
      m_switchWaitDelay = 1.0e-3 * static_cast<double>(value);
      if (m_switchWaitDelay < 0.0) {
        m_switchWaitDelay = 0.0;
      }
      stopSwitchWait();
    } else if (id == kOptionComputerSwitchTwoTap) {
      m_switchTwoTapDelay = 1.0e-3 * static_cast<double>(value);
      if (m_switchTwoTapDelay < 0.0) {
        m_switchTwoTapDelay = 0.0;
      }
      stopSwitchTwoTap();
    } else if (id == kOptionRelativeMouseMoves) {
      newRelativeMoves = (value != 0);
    } else if (id == kOptionDefaultLockToComputerState) {
      m_defaultLockToComputerState = (value != 0);
    } else if (id == kOptionDisableLockToComputer) {
      m_disableLockToComputer = (value != 0);
    } else if (id == kOptionClipboardSharing) {
      m_enableClipboard = value;
      if (!m_enableClipboard) {
        LOG_INFO("clipboard sharing is disabled");
      }
    } else if (id == kOptionClipboardSharingSize) {
      if (value <= 0) {
        m_maximumClipboardSize = 0;
        LOG_INFO(
            "clipboard sharing is disabled because the "
            "maximum shared clipboard size is set to 0"
        );
      } else {
        m_maximumClipboardSize = static_cast<size_t>(value);
      }
      // let the platform layer refuse an oversized file list before it is
      // read into memory; reading hundreds of megabytes blocks the core
      // event thread and freezes the mouse.
      deskflow::fileclip::setMaxPayloadSize(m_maximumClipboardSize * 1024);
    }
  }
  if (m_relativeMoves && !newRelativeMoves) {
    stopRelativeMoves();
  }
  m_relativeMoves = newRelativeMoves;
  m_protocol = Settings::networkProtocol();
}

void Server::handleShapeChanged(BaseClientProxy *client)
{
  if (!m_clientSet.contains(client)) {
    return;
  }

  LOG_DEBUG("computer \"%s\" shape changed", getName(client).c_str());

  // update jump coordinate
  int32_t x;
  int32_t y;
  client->getCursorPos(x, y);
  client->setJumpCursorPos(x, y);

  // update the mouse coordinates
  if (client == m_active) {
    m_x = x;
    m_y = y;
  }

  // handle resolution change to primary computer
  if (client == m_primaryClient) {
    if (client == m_active) {
      onMouseMovePrimary(m_x, m_y);
    } else {
      onMouseMoveSecondary(0, 0);
    }
  }
}

void Server::handleClipboardGrabbed(const Event &event, BaseClientProxy *grabber)
{
  const auto *info = static_cast<const IComputer::ClipboardInfo *>(event.getData());
  uint32_t wireSeq = info->m_sequenceNumber;
  // Windows reports GetClipboardSequenceNumber() (often thousands). Wire uses compact monotonic seq.
  if (grabber == m_primaryClient) {
    // Propose the next barrier seq without committing it yet: clipboardSeqNum aliases
    // m_barrier.m_seqNum, so pre-increment made every primary re-grab look like a duplicate
    // and skipped resync (file copy after text never reached tryHandlePrimaryFileOffer).
    wireSeq = m_clipboardSlots.slot(info->m_id).m_barrier.m_seqNum + 1u;
  }
  m_clipboardOrchestrator.onClipboardGrabbed(grabber, info->m_id, wireSeq);
}

void Server::handleClipboardChanged(const Event &event, BaseClientProxy *client)
{
  // ignore events from unknown clients
  if (!m_clientSet.contains(client)) {
    return;
  }
  const auto *info = static_cast<const IComputer::ClipboardInfo *>(event.getData());
  onClipboardChanged(client, info->m_id, info->m_sequenceNumber);
  syncClipboardsWhenMouseIdle();
}

void Server::handleKeyDownEvent(const Event &event)
{
  const auto *info = static_cast<IPlatformComputer::KeyInfo *>(event.getData());
  auto lang = AppUtil::instance().getCurrentLanguageCode();
  onKeyDown(
      info->m_key, info->m_mask, info->m_button, lang, info->m_computers.c_str(),
      deskflow::input::inputOriginFromInjection(info->m_fromInjected, info->m_relayExecution)
  );
}

void Server::handleKeyUpEvent(const Event &event)
{
  auto *info = static_cast<IPlatformComputer::KeyInfo *>(event.getData());
  onKeyUp(
      info->m_key, info->m_mask, info->m_button, info->m_computers.c_str(),
      deskflow::input::inputOriginFromInjection(info->m_fromInjected, info->m_relayExecution)
  );
}

void Server::handleKeyRepeatEvent(const Event &event)
{
  const auto *info = static_cast<IPlatformComputer::KeyInfo *>(event.getData());
  auto lang = AppUtil::instance().getCurrentLanguageCode();
  onKeyRepeat(
      info->m_key, info->m_mask, info->m_count, info->m_button, lang,
      deskflow::input::inputOriginFromInjection(info->m_fromInjected, info->m_relayExecution)
  );
}

void Server::handleButtonDownEvent(const Event &event)
{
  const auto *info = static_cast<IPlatformComputer::ButtonInfo *>(event.getData());
  onMouseDown(
      info->m_button, deskflow::input::inputOriginFromInjection(info->m_fromInjected, info->m_relayExecution)
  );
}

void Server::handleButtonUpEvent(const Event &event)
{
  const auto *info = static_cast<IPlatformComputer::ButtonInfo *>(event.getData());
  onMouseUp(
      info->m_button, deskflow::input::inputOriginFromInjection(info->m_fromInjected, info->m_relayExecution)
  );
}

void Server::handleMotionPrimaryEvent(const Event &event)
{
  const auto *info = static_cast<IPlatformComputer::MotionInfo *>(event.getData());
  onMouseMovePrimary(
      info->m_x, info->m_y, deskflow::input::inputOriginFromInjection(info->m_fromInjected, info->m_relayExecution)
  );
}

void Server::handleMotionSecondaryEvent(const Event &event)
{
  const auto *info = static_cast<IPlatformComputer::MotionInfo *>(event.getData());
  onMouseMoveSecondary(
      info->m_x, info->m_y, deskflow::input::inputOriginFromInjection(info->m_fromInjected, info->m_relayExecution)
  );
}

void Server::handleWheelEvent(const Event &event)
{
  const auto *info = static_cast<IPlatformComputer::WheelInfo *>(event.getData());
  onMouseWheel(
      info->m_xDelta, info->m_yDelta,
      deskflow::input::inputOriginFromInjection(info->m_fromInjected, info->m_relayExecution)
  );
}

void Server::handleSwitchWaitTimeout()
{
  // ignore if mouse is locked to computer
  if (isLockedToComputer()) {
    LOG_VERBOSE("locked to computer");
    stopSwitch();
    return;
  }

  // switch computer
  switchComputer(m_switchComputer, m_switchWaitX, m_switchWaitY, false);
}

void Server::handleClientDisconnected(BaseClientProxy *client)
{
  // client has disconnected.  it might be an old client or an
  // active client.  we don't care so just handle it both ways.
  removeActiveClient(client);
  removeOldClient(client);

  // m_clients always contains the primary (server) computer, so 1 means no remote clients.
  using enum deskflow::core::ConnectionState;
  deskflow::ipc::guiCoreIpcPort().sendConnectionState(m_clients.size() <= 1 ? Listening : Connected);
  sendConnectedClientsIpc();

  delete client;
}

void Server::handleClientCloseTimeout(BaseClientProxy *client)
{
  // client took too long to disconnect.  just dump it.
  LOG_INFO("forced disconnection of client \"%s\"", getName(client).c_str());
  removeOldClient(client);

  delete client;
}

void Server::handleSwitchToComputerEvent(const Event &event)
{
  const auto *info = static_cast<SwitchToComputerInfo *>(event.getData());

  ClientList::const_iterator index = m_clients.find(info->m_computer);
  if (index == m_clients.end()) {
    LOG_VERBOSE("computer \"%s\" not connected locally; relaying mesh INSW", info->m_computer.c_str());
    deskflow::mesh::meshInputSwitchRelayPort().relaySwitchToRemotePeer(QString::fromStdString(info->m_computer));
  } else {
    jumpToComputer(index->second);
  }
}

void Server::handleClientInputSwitchHint(const Event &event, BaseClientProxy *sender)
{
  if (!m_clientSet.contains(sender)) {
    return;
  }
  const auto *info = static_cast<const deskflow::input::InputSwitchHintEventData *>(event.getData());
  if (info == nullptr || info->m_targetScreen.empty()) {
    return;
  }
  LOG_INFO(
      "mesh INSW: client \"%s\" requests switch to \"%s\"", getName(sender).c_str(), info->m_targetScreen.c_str()
  );
  const auto index = m_clients.find(info->m_targetScreen);
  if (index == m_clients.end()) {
    LOG_WARN("mesh INSW: target \"%s\" is not connected", info->m_targetScreen.c_str());
    return;
  }
  jumpToComputer(index->second);
}

void Server::handleSwitchInDirectionEvent(const Event &event)
{
  const auto *info = static_cast<SwitchInDirectionInfo *>(event.getData());

  // jump to computer in chosen direction from center of this computer
  int32_t x = m_x;
  int32_t y = m_y;
  BaseClientProxy *newComputer = getNeighbor(m_active, info->m_direction, x, y);
  if (newComputer == nullptr) {
    LOG_VERBOSE("no neighbor %s", Config::dirName(info->m_direction));
  } else {
    jumpToComputer(newComputer);
  }
}

void Server::handleToggleComputerEvent(const Event &)
{
  // Get the list of connected computers in config order
  std::vector<std::string> computers;
  getClients(computers);

  if (computers.size() < 2) {
    LOG_ERR("not enough computers to toggle");
    return;
  }

  // Find the current active computer
  std::string currentComputer = getName(m_active);
  auto it = std::ranges::find(computers, currentComputer);
  if (it == computers.end()) {
    LOG_ERR("current computer not found in list");
    return;
  }

  // Find the next computer
  auto nextIt = it + 1;
  if (nextIt == computers.end()) {
    nextIt = computers.begin();
  }

  // Find the client for the next computer
  ClientList::const_iterator clientIt = m_clients.find(*nextIt);
  if (clientIt == m_clients.end()) {
    LOG_ERR("next computer not active");
    return;
  }

  jumpToComputer(clientIt->second);
}

void Server::handleKeyboardBroadcastEvent(const Event &event)
{
  const auto *info = static_cast<KeyboardBroadcastInfo *>(event.getData());

  // choose new state
  bool newState;
  switch (info->m_state) {
  default:
  case KeyboardBroadcastInfo::kOn:
    newState = true;
    break;

  case KeyboardBroadcastInfo::kOff:
    newState = false;
    break;

  case KeyboardBroadcastInfo::kToggle:
    newState = !m_keyboardBroadcasting;
    break;
  }

  // enter new state
  if (newState != m_keyboardBroadcasting || info->m_computers != m_keyboardBroadcastingComputers) {
    m_keyboardBroadcasting = newState;
    m_keyboardBroadcastingComputers = info->m_computers;
    LOG(
        (CLOG_DEBUG "keyboard broadcasting %s: %s", m_keyboardBroadcasting ? "on" : "off",
         m_keyboardBroadcastingComputers.c_str())
    );
  }
}

void Server::handleLockCursorToComputerEvent(const Event &event)
{
  const auto *info = static_cast<LockCursorToComputerInfo *>(event.getData());

  // choose new state
  bool newState;
  switch (info->m_state) {
  default:
  case LockCursorToComputerInfo::kOn:
    newState = true;
    break;

  case LockCursorToComputerInfo::kOff:
    newState = false;
    break;

  case LockCursorToComputerInfo::kToggle:
    newState = !m_lockedToComputer;
    break;
  }

  // enter new state
  if (newState != m_lockedToComputer) {
    m_lockedToComputer = newState;
    LOG_INFO("cursor %s current computer", m_lockedToComputer ? "locked to" : "unlocked from");

    m_primaryClient->reconfigure(getActivePrimarySides());
    if (!isLockedToComputerServer()) {
      stopRelativeMoves();
    }
  }
}

void Server::onClipboardChanged(const BaseClientProxy *sender, ClipboardID id, uint32_t seqNum)
{
  m_clipboardOrchestrator.onClipboardContentChanged(sender, id, seqNum);
}

void Server::syncClipboardsWhenMouseIdle()
{
  if (m_clipboardSyncTimer != nullptr) {
    return;
  }

  // copying and sending a large clipboard stalls input, so only start once the mouse rests
  if (const auto waitMs = msUntilMouseIdle(); waitMs > 0) {
    m_clipboardSyncTimer = m_events->newOneShotTimer(static_cast<double>(waitMs) / 1000.0, nullptr);
    m_events->addHandler(EventTypes::Timer, m_clipboardSyncTimer, [this](const auto &) {
      m_events->removeHandler(EventTypes::Timer, m_clipboardSyncTimer);
      m_events->deleteTimer(m_clipboardSyncTimer);
      m_clipboardSyncTimer = nullptr;
      syncClipboardsWhenMouseIdle();
    });
  } else {
    LOG_DEBUG("mouse at rest, syncing clipboards with screen: %s", getName(m_active).c_str());
    syncClipboards();
  }
}

void Server::notifyInputMayPaste()
{
  bool cancelledPendingIdleSyncTimer = false;
  if (m_clipboardSyncTimer != nullptr) {
    m_events->removeHandler(EventTypes::Timer, m_clipboardSyncTimer);
    m_events->deleteTimer(m_clipboardSyncTimer);
    m_clipboardSyncTimer = nullptr;
    cancelledPendingIdleSyncTimer = true;
    LOG_DEBUG("input before idle sync: advancing in-flight clipboard to %s", getName(m_active).c_str());
  }
  if (m_active != nullptr) {
    m_active->finishClipboardTransfers();
  }
  if (deskflow::server::clipboardIdleSyncShouldRescheduleAfterPasteNotify(cancelledPendingIdleSyncTimer)) {
    syncClipboardsWhenMouseIdle();
  }
}

qint64 Server::msUntilMouseIdle() const
{
  const auto sinceMouseMs = m_sinceMouseActivity.isValid() ? m_sinceMouseActivity.elapsed() : kMouseIdleMs;
  return std::max(kMouseIdleMs - sinceMouseMs, qint64{0});
}

void Server::broadcastMeshHostState()
{
  std::vector<deskflow::IStream *> streams;
  streams.reserve(m_clients.size());
  for (ClientList::const_iterator index = m_clients.begin(); index != m_clients.end(); ++index) {
    if (deskflow::IStream *stream = index->second->getStream(); stream != nullptr) {
      streams.push_back(stream);
    }
  }
  deskflow::mesh::meshHostStateWirePort().broadcastHostState(streams);
}

void Server::onScreensaver(bool activated)
{
  LOG_DEBUG("onScreenSaver %s", activated ? "activated" : "deactivated");
  deskflow::mesh::MeshHostStateRegistry::setScreensaverActive(activated);
  broadcastMeshHostState();

  if (activated) {
    // save current computer and position
    m_activeSaver = m_active;
    m_xSaver = m_x;
    m_ySaver = m_y;

    // jump to primary computer
    if (m_active != m_primaryClient) {
      switchComputer(m_primaryClient, 0, 0, true);
    }
  } else {
    // jump back to previous computer and position.  we must check
    // that the position is still valid since the computer may have
    // changed resolutions while the computer saver was running.
    if (m_activeSaver != nullptr && m_activeSaver != m_primaryClient) {
      // check position
      BaseClientProxy *computer = m_activeSaver;
      int32_t x;
      int32_t y;
      int32_t w;
      int32_t h;
      computer->getShape(x, y, w, h);
      int32_t zoneSize = getJumpZoneSize(computer);
      if (m_xSaver < x + zoneSize) {
        m_xSaver = x + zoneSize;
      } else if (m_xSaver >= x + w - zoneSize) {
        m_xSaver = x + w - zoneSize - 1;
      }
      if (m_ySaver < y + zoneSize) {
        m_ySaver = y + zoneSize;
      } else if (m_ySaver >= y + h - zoneSize) {
        m_ySaver = y + h - zoneSize - 1;
      }

      // jump
      switchComputer(computer, m_xSaver, m_ySaver, false);
    }

    // reset state
    m_activeSaver = nullptr;
  }

  // send message to all clients
  for (ClientList::const_iterator index = m_clients.begin(); index != m_clients.end(); ++index) {
    BaseClientProxy *client = index->second;
    client->screensaver(activated);
  }
}

void Server::onKeyDown(
    KeyID id, KeyModifierMask mask, KeyButton button, const std::string &lang, const char *computers,
    const deskflow::input::InputOrigin origin
)
{
  LOG_VERBOSE("onKeyDown id=%d mask=0x%04x button=0x%04x lang=%s", id, mask, button, lang.c_str());
  assert(m_active != nullptr);
  if (deskflow::mesh::defaultConfigurablePanicKeyHandler().tryConsumeLocalKey(
          id, mask, deskflow::input::isLocalPhysical(origin), [this](deskflow::mesh::PanicAction action) {
            if (action == deskflow::mesh::PanicAction::ReclaimPrimary && m_primaryClient != nullptr) {
              jumpToComputer(m_primaryClient);
            } else {
              deskflow::ipc::guiCoreIpcPort().sendMeshPanicDisconnect();
            }
          })) {
    return;
  }
  if (!meshRelayKeyToActive(origin)) {
    LOG_INFO(
        "mesh outbound: drop injected key down id=%d button=0x%04x (active=%s)", id, button, getName(m_active).c_str()
    );
    if (button != 0) {
      m_meshSuppressedKeyButtons.insert(button);
    }
    return;
  }
  if (button != 0) {
    m_meshSuppressedKeyButtons.erase(button);
  }
  notifyInputMayPaste();

  // relay
  if (!m_keyboardBroadcasting && IKeyState::KeyInfo::isDefault(computers)) {
    m_active->keyDown(id, mask, button, lang);
  } else {
    if (!computers && m_keyboardBroadcasting) {
      computers = m_keyboardBroadcastingComputers.c_str();
      if (IKeyState::KeyInfo::isDefault(computers)) {
        computers = "*";
      }
    }
    for (ClientList::const_iterator index = m_clients.begin(); index != m_clients.end(); ++index) {
      if (IKeyState::KeyInfo::contains(computers, index->first)) {
        index->second->keyDown(id, mask, button, lang);
      }
    }
  }
}

void Server::onKeyUp(
    KeyID id, KeyModifierMask mask, KeyButton button, const char *computers, const deskflow::input::InputOrigin origin
)
{
  LOG_VERBOSE("onKeyUp id=%d mask=0x%04x button=0x%04x", id, mask, button);
  assert(m_active != nullptr);
  if (button != 0 && m_meshSuppressedKeyButtons.erase(button) > 0) {
    LOG_VERBOSE("mesh outbound: suppressed matching key up button=0x%04x", button);
    return;
  }
  if (!meshRelayKeyToActive(origin)) {
    LOG_INFO("mesh outbound: drop injected key up id=%d (active=%s)", id, getName(m_active).c_str());
    return;
  }

  // relay
  if (!m_keyboardBroadcasting && IKeyState::KeyInfo::isDefault(computers)) {
    m_active->keyUp(id, mask, button);
  } else {
    if (!computers && m_keyboardBroadcasting) {
      computers = m_keyboardBroadcastingComputers.c_str();
      if (IKeyState::KeyInfo::isDefault(computers)) {
        computers = "*";
      }
    }
    for (ClientList::const_iterator index = m_clients.begin(); index != m_clients.end(); ++index) {
      if (IKeyState::KeyInfo::contains(computers, index->first)) {
        index->second->keyUp(id, mask, button);
      }
    }
  }
}

void Server::onKeyRepeat(
    KeyID id, KeyModifierMask mask, int32_t count, KeyButton button, const std::string &lang,
    const deskflow::input::InputOrigin origin
)
{
  LOG(
      (CLOG_VERBOSE "onKeyRepeat id=%d mask=0x%04x count=%d button=0x%04x lang=\"%s\"", id, mask, count, button,
       lang.c_str())
  );
  assert(m_active != nullptr);
  if (button != 0 && m_meshSuppressedKeyButtons.count(button) > 0) {
    return;
  }
  if (!meshRelayKeyToActive(origin)) {
    LOG_VERBOSE("mesh outbound: drop injected key repeat id=%d", id);
    return;
  }

  // relay
  m_active->keyRepeat(id, mask, count, button, lang);
}

bool Server::shouldSuppressMeshBorderSwitch() const
{
  const deskflow::input::InputOwnershipService::MeshMillis msSince =
      m_sinceLastComputerSwitch.isValid() ? m_sinceLastComputerSwitch.elapsed() : -1;
  return m_inputOwnershipPort.shouldSuppressBorderSwitch(ipcMeshOutboundPeerConnectedForArbitration(), msSince);
}

bool Server::meshRelayPointerToActive(const deskflow::input::InputOrigin origin) const
{
  return m_inputOwnershipPort.shouldRelayPointerToActive(
      ipcMeshOutboundPeerConnectedForArbitration(), m_active == m_primaryClient, origin
  );
}

bool Server::meshRelayKeyToActive(const deskflow::input::InputOrigin origin) const
{
  return m_inputOwnershipPort.shouldRelayKeyToActive(
      ipcMeshOutboundPeerConnectedForArbitration(), m_active == m_primaryClient, origin
  );
}

void Server::meshMarkSuppressedPointerDown(const ButtonID id)
{
  m_meshSuppressedMouseButtons.insert(id);
}

bool Server::meshConsumeSuppressedPointerUp(const ButtonID id, const deskflow::input::InputOrigin origin)
{
  if (meshRelayPointerToActive(origin)) {
    m_meshSuppressedMouseButtons.erase(id);
    return false;
  }
  if (m_meshSuppressedMouseButtons.erase(id) == 0) {
    return false;
  }
  LOG_VERBOSE("mesh outbound: suppressed matching mouse up id=%d", id);
  return true;
}

void Server::onMouseDown(ButtonID id, const deskflow::input::InputOrigin origin)
{
  LOG_VERBOSE("onMouseDown id=%d", id);
  m_sinceMouseActivity.start();
  assert(m_active != nullptr);
  if (!meshRelayPointerToActive(origin)) {
    LOG_INFO(
        "mesh outbound: drop injected mouse down id=%d (active=%s)", id, getName(m_active).c_str()
    );
    meshMarkSuppressedPointerDown(id);
    return;
  }
  m_meshSuppressedMouseButtons.erase(id);
  if (m_active != m_primaryClient && m_primaryClient != nullptr) {
    int32_t px = 0;
    int32_t py = 0;
    m_primaryClient->getCursorPos(px, py);
    const deskflow::input::InputOwnershipService::MeshMillis msSince =
        m_sinceLastComputerSwitch.isValid() ? m_sinceLastComputerSwitch.elapsed() : -1;
    if (m_inputOwnershipPort.shouldReclaimPrimaryFromPointer(
            ipcMeshOutboundPeerConnectedForArbitration(), origin, 0, 0, true, msSince
        )) {
      int32_t ax = 0;
      int32_t ay = 0;
      int32_t aw = 0;
      int32_t ah = 0;
      m_primaryClient->getShape(ax, ay, aw, ah);
      deskflow::input::IInputOwnershipPort::nudgeCursorOffJumpZone(
          ax, ay, aw, ah, getJumpZoneSize(m_primaryClient), px, py
      );
      LOG_INFO("reclaiming primary from local mouse button at %d,%d", px, py);
      switchComputer(m_primaryClient, px, py, false);
    }
  }
  notifyInputMayPaste();

  // relay
  m_active->mouseDown(id);
}

void Server::onMouseUp(ButtonID id, const deskflow::input::InputOrigin origin)
{
  LOG_VERBOSE("onMouseUp id=%d", id);
  m_sinceMouseActivity.start();
  assert(m_active != nullptr);
  if (meshConsumeSuppressedPointerUp(id, origin)) {
    return;
  }
  if (!meshRelayPointerToActive(origin)) {
    LOG_INFO("mesh outbound: drop injected mouse up id=%d (active=%s)", id, getName(m_active).c_str());
    return;
  }

  // relay
  m_active->mouseUp(id);
}

bool Server::onMouseMovePrimary(int32_t x, int32_t y, const deskflow::input::InputOrigin origin)
{
  LOG_VERBOSE("onMouseMovePrimary %d,%d", x, y);
  m_sinceMouseActivity.start();

  using deskflow::mesh::input::PrimaryMotionAction;

  const bool mesh = ipcMeshOutboundPeerConnectedForArbitration();
  const bool activeIsPrimary = m_active == m_primaryClient;

  // mouse move on primary (server's) computer
  if (!activeIsPrimary) {
    const PrimaryMotionAction action = m_inputOwnershipPort.primaryMotion(mesh, false, origin);
    if (action == PrimaryMotionAction::ReclaimPrimaryFromInjected ||
        action == PrimaryMotionAction::ReclaimPrimaryFromPhysical) {
      const int32_t mdx = std::abs(x - m_x);
      const int32_t mdy = std::abs(y - m_y);
      const deskflow::input::InputOwnershipService::MeshMillis msSince =
          m_sinceLastComputerSwitch.isValid() ? m_sinceLastComputerSwitch.elapsed() : -1;
      if (m_inputOwnershipPort.shouldReclaimPrimaryFromPointer(
              ipcMeshOutboundPeerConnectedForArbitration(), origin, mdx, mdy, false, msSince
          )) {
        int32_t px = x;
        int32_t py = y;
        int32_t ax = 0;
        int32_t ay = 0;
        int32_t aw = 0;
        int32_t ah = 0;
        m_primaryClient->getShape(ax, ay, aw, ah);
        deskflow::input::IInputOwnershipPort::nudgeCursorOffJumpZone(
            ax, ay, aw, ah, getJumpZoneSize(m_primaryClient), px, py
        );
        const char *reason = deskflow::input::isLocalPhysical(origin) ? "local" : "injected";
        LOG_INFO("mesh outbound: reclaiming primary from %s mouse motion at %d,%d", reason, px, py);
        switchComputer(m_primaryClient, px, py, false);
      }
    }
    return true;
  }

  switch (m_inputOwnershipPort.primaryMotion(mesh, true, origin)) {
  case PrimaryMotionAction::UpdateInjectedPositionOnly:
    m_xDelta2 = m_xDelta;
    m_yDelta2 = m_yDelta;
    m_xDelta = x - m_x;
    m_yDelta = y - m_y;
    m_x = x;
    m_y = y;
    LOG_VERBOSE("mesh outbound: injected motion on primary — update position only at %d,%d (no border switch)", x, y);
    noSwitch(x, y);
    return false;
  case PrimaryMotionAction::LocalBorderSwitch:
    break;
  default:
    return true;
  }

  // save last delta
  m_xDelta2 = m_xDelta;
  m_yDelta2 = m_yDelta;

  // save current delta
  m_xDelta = x - m_x;
  m_yDelta = y - m_y;

  // save position
  m_x = x;
  m_y = y;

  // get computer shape
  int32_t ax;
  int32_t ay;
  int32_t aw;
  int32_t ah;
  m_active->getShape(ax, ay, aw, ah);
  int32_t zoneSize = getJumpZoneSize(m_active);

  // clamp position to computer
  int32_t xc = x;
  int32_t yc = y;
  if (xc < ax + zoneSize) {
    xc = ax;
  } else if (xc >= ax + aw - zoneSize) {
    xc = ax + aw - 1;
  }
  if (yc < ay + zoneSize) {
    yc = ay;
  } else if (yc >= ay + ah - zoneSize) {
    yc = ay + ah - 1;
  }

  // see if we should change computers
  // when the cursor is in a corner, there may be a computer either
  // horizontally or vertically.  check both directions.
  using enum Direction;
  auto dirh = NoDirection;
  auto dirv = NoDirection;
  int32_t xh = x;
  int32_t yv = y;
  if (x < ax + zoneSize) {
    xh -= zoneSize;
    dirh = Left;
  } else if (x >= ax + aw - zoneSize) {
    xh += zoneSize;
    dirh = Right;
  }
  if (y < ay + zoneSize) {
    yv -= zoneSize;
    dirv = Top;
  } else if (y >= ay + ah - zoneSize) {
    yv += zoneSize;
    dirv = Bottom;
  }
  if (dirh == NoDirection && dirv == NoDirection) {
    // still on local computer
    noSwitch(x, y);
    return false;
  }

  // check both horizontally and vertically
  std::array<Direction, 2> dirs = {dirh, dirv};
  std::array<int32_t, 2> xs = {xh, x};
  std::array<int32_t, 2> ys = {y, yv};
  for (int i = 0; i < 2; ++i) {
    Direction dir = dirs.at(i);
    if (dir == NoDirection) {
      continue;
    }
    x = xs.at(i);
    y = ys.at(i);
    // get jump destination
    BaseClientProxy *newComputer = mapToNeighbor(m_active, dir, x, y);

    // should we switch or not?
    if (isSwitchOkay(newComputer, dir, x, y, xc, yc)) {
      if (newComputer != m_active && shouldSuppressMeshBorderSwitch()) {
        noSwitch(x, y);
        return false;
      }
      // switch computer
      switchComputer(newComputer, x, y, false);
      return true;
    }
    if (newComputer != nullptr) {
      const char *detail = "unknown";
      if (m_switchTwoTapDelay > 0.0 && (isSwitchTwoTapStarted() || dir != m_switchDir)) {
        detail = "two-tap";
      } else if (m_switchWaitDelay > 0.0 && isSwitchWaitStarted()) {
        detail = "edge-wait";
      } else {
        if (m_active == m_primaryClient) {
          if (m_cachedPrimaryForeground.fullScreen) {
            detail = "fullscreen";
          } else if (m_cachedPrimaryForeground.maximized) {
            detail = "maximized";
          }
        }
        if (std::strcmp(detail, "unknown") == 0) {
          deskflow::mesh::input::SwitchEvaluationContext switchCtx;
          switchCtx.lockedToComputer = isLockedToComputer();
          switchCtx.preventSwitchWhenFullScreen = m_bootstrapOptions.switchBlockFullscreen;
          switchCtx.preventSwitchWhenMaximized = m_bootstrapOptions.switchBlockMaximized;
          if (m_active == m_primaryClient) {
            switchCtx.activeAppFullScreen = m_cachedPrimaryForeground.fullScreen;
            switchCtx.activeAppMaximized = m_cachedPrimaryForeground.maximized;
          }
          const Config::ScreenOptions *options = m_config->getOptions(getName(m_active));
          if (options == nullptr || !options->contains(kOptionComputerSwitchCorners)) {
            options = m_config->getOptions("");
          }
          if (options != nullptr && options->contains(kOptionComputerSwitchCorners)) {
            switchCtx.cornerMask = static_cast<uint32_t>(options->find(kOptionComputerSwitchCorners)->second);
            const auto sizeIt = options->find(kOptionComputerSwitchCornerSize);
            switchCtx.cornerSize = sizeIt != options->end() ? sizeIt->second : 0;
            switchCtx.activeCornerBits = getCorner(m_active, xc, yc, switchCtx.cornerSize);
          }
          const auto cornerDecision = m_switchPolicy.evaluate(switchCtx);
          if (!cornerDecision.allowed && cornerDecision.blockReason != nullptr &&
              std::strcmp(cornerDecision.blockReason, "locked-to-computer") != 0) {
            detail = "corner";
          }
        }
        if (std::strcmp(detail, "unknown") == 0 && isLockedToComputer()) {
          detail = "screen-lock";
        }
      }
      if (detail != m_lastBorderBlockDetail) {
        LOG_VERBOSE(
            "border cross to \"%s\" on %s blocked at %d,%d (%s)", getName(newComputer).c_str(), Config::dirName(dir), x,
            y, detail
        );
        m_lastBorderBlockDetail = detail;
      }
    }
  }

  return false;
}

void Server::onMouseMoveSecondary(int32_t dx, int32_t dy, const deskflow::input::InputOrigin origin)
{
  LOG_VERBOSE("mouse move on secondary: %+d,%+d", dx, dy);
  m_sinceMouseActivity.start();
  if (dx == 0 && dy == 0) {
    return;
  }

  if (m_active != m_primaryClient && m_primaryClient != nullptr) {
    using deskflow::mesh::input::PrimaryMotionAction;
    const bool mesh = ipcMeshOutboundPeerConnectedForArbitration();
    const PrimaryMotionAction action = m_inputOwnershipPort.primaryMotion(mesh, false, origin);
    if (action == PrimaryMotionAction::ReclaimPrimaryFromInjected ||
        action == PrimaryMotionAction::ReclaimPrimaryFromPhysical) {
      const deskflow::input::InputOwnershipService::MeshMillis msSince =
          m_sinceLastComputerSwitch.isValid() ? m_sinceLastComputerSwitch.elapsed() : -1;
      if (m_inputOwnershipPort.shouldReclaimPrimaryFromPointer(
              ipcMeshOutboundPeerConnectedForArbitration(), origin, dx, dy, false, msSince
          )) {
        int32_t px = 0;
        int32_t py = 0;
        m_primaryClient->getCursorPos(px, py);
        int32_t ax = 0;
        int32_t ay = 0;
        int32_t aw = 0;
        int32_t ah = 0;
        m_primaryClient->getShape(ax, ay, aw, ah);
        deskflow::input::IInputOwnershipPort::nudgeCursorOffJumpZone(
            ax, ay, aw, ah, getJumpZoneSize(m_primaryClient), px, py
        );
        const char *reason = deskflow::input::isLocalPhysical(origin) ? "local" : "injected";
        LOG_INFO(
            "mesh outbound: reclaiming primary from %s secondary motion (%+d,%+d) at %d,%d", reason, dx, dy, px, py
        );
        switchComputer(m_primaryClient, px, py, false);
        return;
      }
    }
    if (action != PrimaryMotionAction::ForwardToRemote) {
      return;
    }
  }

  // TODO: move this to client side and use a qt setting or cli arg instead of env var.
  const static auto adjustEnv = "DESKFLOW_MOUSE_ADJUSTMENT";
  if (const char *envVal = std::getenv(adjustEnv); envVal) {
    try {
      double multiplier = std::stod(envVal);
      dx = static_cast<int32_t>(std::round(dx * multiplier));
      dy = static_cast<int32_t>(std::round(dy * multiplier));
      LOG_VERBOSE("adjusted mouse x %.2f: %+d,%+d", multiplier, dx, dy);
    } catch (const std::exception &e) {
      LOG_ERR("invalid %s value: %s", adjustEnv, e.what());
    }
  }

  // mouse move on secondary (client's) computer
  assert(m_active != nullptr);
  if (m_active == m_primaryClient) {
    // stale event -- we're actually on the primary computer
    return;
  }

  // if doing relative motion on secondary computers and we're locked
  // to the computer (which activates relative moves) then send a
  // relative mouse motion.  when we're doing this we pretend as if
  // the mouse isn't actually moving because we're expecting some
  // program on the secondary computer to warp the mouse on us, so we
  // have no idea where it really is.
  if (m_relativeMoves && isLockedToComputerServer()) {
    LOG_VERBOSE("relative move on %s by %d,%d", getName(m_active).c_str(), dx, dy);
    m_active->mouseRelativeMove(dx, dy);
    return;
  }

  // save old position
  const int32_t xOld = m_x;
  const int32_t yOld = m_y;

  // save last delta
  m_xDelta2 = m_xDelta;
  m_yDelta2 = m_yDelta;

  // save current delta
  m_xDelta = dx;
  m_yDelta = dy;

  // accumulate motion
  m_x += dx;
  m_y += dy;

  // get computer shape
  int32_t ax;
  int32_t ay;
  int32_t aw;
  int32_t ah;
  m_active->getShape(ax, ay, aw, ah);

  // find direction of neighbor and get the neighbor
  bool jump = true;
  BaseClientProxy *newComputer;
  do {
    // clamp position to computer
    int32_t xc = m_x;
    int32_t yc = m_y;
    if (xc < ax) {
      xc = ax;
    } else if (xc >= ax + aw) {
      xc = ax + aw - 1;
    }
    if (yc < ay) {
      yc = ay;
    } else if (yc >= ay + ah) {
      yc = ay + ah - 1;
    }

    Direction dir;
    using enum Direction;
    if (m_x < ax) {
      dir = Left;
    } else if (m_x > ax + aw - 1) {
      dir = Right;
    } else if (m_y < ay) {
      dir = Top;
    } else if (m_y > ay + ah - 1) {
      dir = Bottom;
    } else {
      // we haven't left the computer
      newComputer = m_active;
      jump = false;

      // if waiting and mouse is not on the border we're waiting
      // on then stop waiting.  also if it's not on the border
      // then arm the double tap.
      if (m_switchComputer != nullptr) {
        bool clearWait;
        int32_t zoneSize = m_primaryClient->getJumpZoneSize();
        switch (m_switchDir) {
        case Left:
          clearWait = (m_x >= ax + zoneSize);
          break;

        case Right:
          clearWait = (m_x <= ax + aw - 1 - zoneSize);
          break;

        case Top:
          clearWait = (m_y >= ay + zoneSize);
          break;

        case Bottom:
          clearWait = (m_y <= ay + ah - 1 + zoneSize);
          break;

        default:
          clearWait = false;
          break;
        }
        if (clearWait) {
          // still on local computer
          noSwitch(m_x, m_y);
        }
      }

      // skip rest of block
      break;
    }

    // try to switch computer.  get the neighbor.
    newComputer = mapToNeighbor(m_active, dir, m_x, m_y);

    // see if we should switch
    if (!isSwitchOkay(newComputer, dir, m_x, m_y, xc, yc)) {
      newComputer = m_active;
      jump = false;
    }
  } while (false);

  if (jump && newComputer != m_active && shouldSuppressMeshBorderSwitch()) {
    jump = false;
  }

  if (jump) {
    int32_t newX = m_x;
    int32_t newY = m_y;

    // switch computers
    switchComputer(newComputer, newX, newY, false);
  } else {
    // same computer.  clamp mouse to edge.
    m_x = xOld + dx;
    m_y = yOld + dy;
    if (m_x < ax) {
      m_x = ax;
      LOG_VERBOSE("clamp to left of \"%s\"", getName(m_active).c_str());
    } else if (m_x > ax + aw - 1) {
      m_x = ax + aw - 1;
      LOG_VERBOSE("clamp to right of \"%s\"", getName(m_active).c_str());
    }
    if (m_y < ay) {
      m_y = ay;
      LOG_VERBOSE("clamp to top of \"%s\"", getName(m_active).c_str());
    } else if (m_y > ay + ah - 1) {
      m_y = ay + ah - 1;
      LOG_VERBOSE("clamp to bottom of \"%s\"", getName(m_active).c_str());
    }

    // warp cursor if it moved.
    if (m_x != xOld || m_y != yOld) {
      LOG_VERBOSE("move on %s to %d,%d", getName(m_active).c_str(), m_x, m_y);
      m_active->mouseMove(m_x, m_y);
    }
  }
}

void Server::onMouseWheel(int32_t xDelta, int32_t yDelta, const deskflow::input::InputOrigin origin)
{
  LOG_VERBOSE("onMouseWheel %+d,%+d", xDelta, yDelta);
  m_sinceMouseActivity.start();
  assert(m_active != nullptr);
  if (!meshRelayPointerToActive(origin)) {
    LOG_VERBOSE("mesh outbound: drop injected mouse wheel %+d,%+d (active=%s)", xDelta, yDelta, getName(m_active).c_str());
    return;
  }

  // relay
  m_active->mouseWheel(xDelta, yDelta);
}

bool Server::addClient(BaseClientProxy *client)
{
  std::string name = getName(client);
  if (m_clients.contains(name)) {
    return false;
  }

  // add event handlers
  m_events->addHandler(EventTypes::ComputerShapeChanged, client->getEventTarget(), [this, client](const auto &) {
    handleShapeChanged(client);
  });
  m_events->addHandler(EventTypes::ClipboardGrabbed, client->getEventTarget(), [this, client](const auto &e) {
    handleClipboardGrabbed(e, client);
  });
  m_events->addHandler(EventTypes::ClipboardChanged, client->getEventTarget(), [this, client](const auto &e) {
    handleClipboardChanged(e, client);
  });
  m_events->addHandler(EventTypes::ClientInputSwitchHint, client->getEventTarget(), [this, client](const auto &e) {
    handleClientInputSwitchHint(e, client);
  });

  // add to list
  m_clientSet.insert(client);
  m_clients.try_emplace(name, client);

  if (client != m_primaryClient) {
    m_clipboardOrchestrator.registerPeerCapabilities(name, client->fileClipboardSupported());
  }

  // initialize client data
  int32_t x;
  int32_t y;
  client->getCursorPos(x, y);
  client->setJumpCursorPos(x, y);

  // tell primary client about the active sides
  m_primaryClient->reconfigure(getActivePrimarySides());

  // Client proxy seq restarts after reconnect; drop stale offer/seq for this screen.
  for (ClipboardID id = 0; id < kClipboardEnd; ++id) {
    auto &clipboard = m_clipboardSlots.slot(id);
    if (clipboard.m_clipboardOwner == name) {
      m_clipboardOrchestrator.primaryTransfer().resetFileOffer(id);
      clipboard.m_barrier.m_seqNum = 0;
      clipboard.m_file.m_seqNum = 0;
      m_syncedFileSeq[id] = 0;
    }
  }

  updateLazyFileClipboard();
  return true;
}

void Server::updateLazyFileClipboard()
{
  std::vector<std::string> secondaryPeers;
  secondaryPeers.reserve(m_clients.size());
  for (const auto &[name, client] : m_clients) {
    if (client == m_primaryClient) {
      continue;
    }
    secondaryPeers.push_back(name);
  }
  m_clipboardOrchestrator.syncLazyFileClipboard(secondaryPeers);
  m_computer->applyLazyFileClipboardPolicy(m_clipboardOrchestrator.lazyFileClipboardEnabled());
}

bool Server::peerSupportsLazyFile(const BaseClientProxy *client) const
{
  if (client == nullptr) {
    return false;
  }
  return m_clipboardOrchestrator.peerSupportsLazyFile(client->fileClipboardSupported(), getName(client));
}

bool Server::removeClient(BaseClientProxy *client)
{
  using enum EventTypes;
  // return false if not in list
  ClientSet::iterator i = m_clientSet.find(client);
  if (i == m_clientSet.end()) {
    return false;
  }

  // remove event handlers
  m_events->removeHandler(ComputerShapeChanged, client->getEventTarget());
  m_events->removeHandler(ClipboardGrabbed, client->getEventTarget());
  m_events->removeHandler(ClipboardChanged, client->getEventTarget());
  m_events->removeHandler(ClientInputSwitchHint, client->getEventTarget());

  cleanupFileClipboardForClient(client);

  {
    const std::string peer = getName(client);
    const auto clipIt = m_clipboardDataSessions.find(peer);
    if (clipIt != m_clipboardDataSessions.end()) {
      if (clipIt->second) {
        clipIt->second->clearOnClosed();
      }
      m_clipboardDataSessions.erase(clipIt);
    }
  }

  if (client != m_primaryClient) {
    m_clipboardOrchestrator.unregisterPeer(getName(client));
  }

  // remove from list
  m_clients.erase(getName(client));
  m_clientSet.erase(i);

  updateLazyFileClipboard();
  return true;
}

void Server::closeClient(BaseClientProxy *client, const char *msg)
{
  assert(client != m_primaryClient);
  assert(msg != nullptr);

  // send message to client.  this message should cause the client
  // to disconnect.  we add this client to the closed client list
  // and install a timer to remove the client if it doesn't respond
  // quickly enough.  we also remove the client from the active
  // client list since we're not going to listen to it anymore.
  // note that this method also works on clients that are not in
  // the m_clients list.  adoptClient() may call us with such a
  // client.
  LOG_INFO("disconnecting client \"%s\"", getName(client).c_str());

  // send message
  // FIXME -- avoid type cast (kinda hard, though)
  auto clientProxy = static_cast<ClientProxy *>(client);
  clientProxy->close(msg);

  // install timer.  wait timeout seconds for client to close.
  double timeout = 5.0;
  EventQueueTimer *timer = m_events->newOneShotTimer(timeout, nullptr);
  m_events->addHandler(EventTypes::Timer, timer, [this, client](const auto &) { handleClientCloseTimeout(client); });

  // move client to closing list
  removeClient(client);

  m_oldClients.try_emplace(client, timer);

  // if this client is the active computer then we have to
  // jump off of it
  forceLeaveClient(client);
}

void Server::closeClients(const ServerConfig &config)
{
  // collect the clients that are connected but are being dropped
  // from the configuration (or who's canonical name is changing).
  using RemovedClients = std::set<BaseClientProxy *>;
  RemovedClients removed;
  for (auto index = m_clients.begin(); index != m_clients.end(); ++index) {
    if (!config.isCanonicalName(index->first)) {
      removed.insert(index->second);
    }
  }

  // don't close the primary client
  removed.erase(m_primaryClient);

  // now close them.  we collect the list then close in two steps
  // because closeClient() modifies the collection we iterate over.
  for (auto &client : removed) {
    closeClient(client, kMsgCClose);
  }
}

void Server::removeActiveClient(BaseClientProxy *client)
{
  if (removeClient(client)) {
    forceLeaveClient(client);
    m_events->removeHandler(EventTypes::ClientProxyDisconnected, client);
    if (m_clients.size() == 1 && m_oldClients.empty()) {
      m_events->addEvent(Event(EventTypes::ServerDisconnected, this));
    }
  }
}

void Server::removeOldClient(BaseClientProxy *client)
{
  using enum EventTypes;
  OldClients::iterator i = m_oldClients.find(client);
  if (i != m_oldClients.end()) {
    m_events->removeHandler(ClientProxyDisconnected, client);
    m_events->removeHandler(Timer, i->second);
    m_events->deleteTimer(i->second);
    m_oldClients.erase(i);
    if (m_clients.size() == 1 && m_oldClients.empty()) {
      m_events->addEvent(Event(ServerDisconnected, this));
    }
  }
}

void Server::forceLeaveClient(const BaseClientProxy *client)
{
  if (const auto *active = (m_activeSaver != nullptr) ? m_activeSaver : m_active; active == client) {
    // record new position (center of primary computer)
    m_primaryClient->getCursorCenter(m_x, m_y);

    // stop waiting to switch to this client
    if (active == m_switchComputer) {
      stopSwitch();
    }

    // don't notify active computer since it has probably already
    // disconnected.
    LOG(
        (CLOG_INFO "jump from \"%s\" to \"%s\" at %d,%d", getName(active).c_str(), getName(m_primaryClient).c_str(),
         m_x, m_y)
    );

    // cut over
    m_active = m_primaryClient;

    // enter new computer (unless we already have because of the
    // screen saver)
    if (m_activeSaver == nullptr) {
      m_primaryClient->enter(m_x, m_y, m_seqNum, m_primaryClient->getToggleMask(), false);
    }
  }

  // if this computer had the cursor when the screen saver activated
  // then we can't switch back to it when the screen saver
  // deactivates.
  if (m_activeSaver == client) {
    m_activeSaver = nullptr;
  }

  // tell primary client about the active sides
  m_primaryClient->reconfigure(getActivePrimarySides());
}


void Server::cleanupFileClipboardForClient(BaseClientProxy *client)
{
  m_clipboardOrchestrator.onPeerDisconnected(client);
}

void Server::onFileClipboardOffer(BaseClientProxy *sender, ClipboardID id, uint32_t seq, const std::string &descriptor)
{
  m_clipboardOrchestrator.onFileClipboardOffer(sender, id, seq, descriptor);
}

void Server::onMeshOutboundRelayedFileOffer(
    ClipboardID id, uint32_t seq, const std::string &ownerScreen, const std::string &descriptor
)
{
  std::string owner = ownerScreen;
  if (owner.empty()) {
    for (const auto &[name, client] : m_clients) {
      if (client != m_primaryClient) {
        owner = name;
        break;
      }
    }
  }
  m_clipboardOrchestrator.adoptMeshOutboundRelayedFileOffer(owner, id, seq, descriptor);
}

void Server::onFileClipboardFetch(BaseClientProxy *client, ClipboardID id, uint32_t seq)
{
  m_clipboardOrchestrator.onFileClipboardFetch(client, id, seq);
}

void Server::onFileClipboardChunk(
    BaseClientProxy *client, ClipboardID id, uint32_t seq, uint32_t entryIndex, uint64_t offset, const std::string &data
)
{
  m_clipboardOrchestrator.onFileClipboardChunk(client, id, seq, entryIndex, offset, data);
}

void Server::onFileClipboardFinish(
    BaseClientProxy *client, ClipboardID id, uint32_t seq, uint32_t entryIndex, const std::string &digest
)
{
  m_clipboardOrchestrator.onFileClipboardFinish(client, id, seq, entryIndex, digest);
}

void Server::onFileClipboardCancel(BaseClientProxy *client, ClipboardID id, uint32_t seq, uint8_t reasonByte)
{
  m_clipboardOrchestrator.onFileClipboardCancel(client, id, seq, reasonByte);
}
