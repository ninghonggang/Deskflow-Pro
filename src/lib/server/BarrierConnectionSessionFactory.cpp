/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/connection/IConnectionSessionFactory.h"

#include "server/ClientProxyUnknown.h"

namespace deskflow::connection {

ClientProxyUnknown *BarrierConnectionSessionFactory::createUnknownClient(
    deskflow::IStream *stream, const double handshakeTimeoutSeconds, Server *server, IEventQueue *events
) const
{
  return new ClientProxyUnknown(stream, handshakeTimeoutSeconds, server, events);
}

const IConnectionSessionFactory &connectionSessionFactory()
{
  static const BarrierConnectionSessionFactory factory;
  return factory;
}

} // namespace deskflow::connection