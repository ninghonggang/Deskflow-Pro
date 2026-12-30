/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "net/NetworkAddress.h"

#include "net/SecurityLevel.h"

#include <memory>
#include <set>
#include <vector>

class IDataSocket;
class IEventQueue;
class IListenSocket;
class ISocketFactory;
class Server;
namespace deskflow::clipboard::transport {
class ClipboardDataSession;
}

class ClipboardDataListener
{
public:
  ClipboardDataListener(
      const NetworkAddress &address, std::unique_ptr<ISocketFactory> socketFactory, IEventQueue *events,
      SecurityLevel securityLevel, Server *server
  );
  ~ClipboardDataListener();

  ClipboardDataListener(const ClipboardDataListener &) = delete;
  ClipboardDataListener &operator=(const ClipboardDataListener &) = delete;

  void stop();

  void setServer(Server *server);

private:
  void start();
  void handleConnecting();
  void handleAccepted(IDataSocket *socket);
  void removeSocket(IDataSocket *socket);

  std::unique_ptr<ISocketFactory> m_socketFactory;
  IEventQueue *m_events = nullptr;
  SecurityLevel m_securityLevel = SecurityLevel::PlainText;
  NetworkAddress m_address;
  IListenSocket *m_listen = nullptr;
  std::set<IDataSocket *> m_clientSockets;
  std::vector<std::unique_ptr<deskflow::clipboard::transport::ClipboardDataSession>> m_sessions;
  Server *m_server = nullptr;
};