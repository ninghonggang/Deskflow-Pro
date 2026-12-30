/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/discovery/IDiscoveryTransport.h"

#include <memory>

namespace deskflow::discovery {

std::unique_ptr<IDiscoveryServerResponder> createUdpDiscoveryServerResponder(const quint16 servicePort)
{
  return std::make_unique<UdpDiscoveryServerResponder>(servicePort);
}

const IDiscoveryClientTransport &defaultDiscoveryClientTransport()
{
  static UdpDiscoveryClientTransport transport;
  return transport;
}

Result UdpDiscoveryClientTransport::locateServer(const QString &clientScreenName, int timeoutMs) const
{
  return findServer(clientScreenName, timeoutMs);
}

Result UdpDiscoveryClientTransport::locateServer(const DiscoveryLocateOptions &options) const
{
  if (options.directedHints.isEmpty()) {
    return findServer(options.clientScreenName, options.timeoutMs, options.discoveryPort);
  }
  return findServer(options.clientScreenName, options.timeoutMs, options.discoveryPort, options.directedHints);
}

UdpDiscoveryServerResponder::UdpDiscoveryServerResponder(quint16 servicePort, quint16 discoveryPort)
    : m_responder(servicePort, discoveryPort)
{
}

UdpDiscoveryServerResponder::~UdpDiscoveryServerResponder() = default;

bool UdpDiscoveryServerResponder::startListening()
{
  return m_responder.startListening();
}

void UdpDiscoveryServerResponder::setAllowedClients(const QSet<QString> &names)
{
  m_responder.setAllowedClients(names);
}

} // namespace deskflow::discovery