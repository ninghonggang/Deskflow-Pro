/*
 * Deskflow-Pro — discovery port (MB-D1)
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/ServerDiscovery.h"

#include <QSet>
#include <QString>

#include <memory>

namespace deskflow::discovery {

struct DiscoveryLocateOptions
{
  QString clientScreenName;
  int timeoutMs = 2500;
  quint16 discoveryPort = kDiscoveryPort;
  QList<QHostAddress> directedHints;
};

/** Client-side UDP discovery (wraps @ref findServer). */
class IDiscoveryClientTransport
{
public:
  virtual ~IDiscoveryClientTransport() = default;
  [[nodiscard]] virtual Result locateServer(const QString &clientScreenName, int timeoutMs = 2500) const = 0;
  [[nodiscard]] virtual Result locateServer(const DiscoveryLocateOptions &options) const = 0;
};

class UdpDiscoveryClientTransport final : public IDiscoveryClientTransport
{
public:
  [[nodiscard]] Result locateServer(const QString &clientScreenName, int timeoutMs = 2500) const override;
  [[nodiscard]] Result locateServer(const DiscoveryLocateOptions &options) const override;
};

/** Server-side UDP responder (wraps @ref Responder). */
class IDiscoveryServerResponder
{
public:
  virtual ~IDiscoveryServerResponder() = default;
  virtual bool startListening() = 0;
  virtual void setAllowedClients(const QSet<QString> &names) = 0;
};

class UdpDiscoveryServerResponder final : public IDiscoveryServerResponder
{
public:
  explicit UdpDiscoveryServerResponder(quint16 servicePort, quint16 discoveryPort = kDiscoveryPort);
  ~UdpDiscoveryServerResponder() override;

  bool startListening() override;
  void setAllowedClients(const QSet<QString> &names) override;

private:
  Responder m_responder;
};

[[nodiscard]] const IDiscoveryClientTransport &defaultDiscoveryClientTransport();

/** Server core: UDP 24801 responder for mesh/TLS discovery. */
[[nodiscard]] std::unique_ptr<IDiscoveryServerResponder> createUdpDiscoveryServerResponder(quint16 servicePort);

} // namespace deskflow::discovery