/*
 * Deskflow-Pro — MB-C1 Barrier client session bootstrap from IStream
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

namespace deskflow {
class IStream;
}

class IEventQueue;
class Server;

class ClientProxyUnknown;

namespace deskflow::connection {

class IConnectionSessionFactory
{
public:
  virtual ~IConnectionSessionFactory() = default;

  [[nodiscard]] virtual ClientProxyUnknown *createUnknownClient(
      deskflow::IStream *stream, double handshakeTimeoutSeconds, Server *server, IEventQueue *events
  ) const = 0;
};

class BarrierConnectionSessionFactory final : public IConnectionSessionFactory
{
public:
  [[nodiscard]] ClientProxyUnknown *createUnknownClient(
      deskflow::IStream *stream, double handshakeTimeoutSeconds, Server *server, IEventQueue *events
  ) const override;
};

[[nodiscard]] const IConnectionSessionFactory &connectionSessionFactory();

} // namespace deskflow::connection