/*
 * Deskflow-Pro — optional ICMP ping + TCP port reachability (background thread).
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include <QString>
#include <QtGlobal>
#include <functional>

class QObject;

namespace deskflow::common::adapters {

struct PeerReachabilityOptions
{
  QString host;
  quint16 port = 24800;
  /** When true, ping is tried first; failure still falls through to TCP (firewalls often block ICMP). */
  bool tryPing = false;
  /**
   * Plain QTcpSocket to a TLS listen port starts accept and stalls until timeout if the peer
   * disconnects without a ClientHello. Mesh dials must use real TLS instead.
   */
  bool usePlainTcpProbe = true;
  int pingTimeoutMs = 1500;
  int tcpTimeoutMs = 2000;
};

struct PeerReachabilityResult
{
  bool reachable = false;
  bool pingAttempted = false;
  bool pingOk = false;
  bool tcpOk = false;
};

class PeerReachabilityProbe
{
public:
  using Callback = std::function<void(PeerReachabilityResult)>;

  /** Blocks the calling thread; do not invoke from the Qt GUI thread. */
  [[nodiscard]] static PeerReachabilityResult probeBlocking(const PeerReachabilityOptions &options);

  /** Runs probeBlocking on the global thread pool; callback runs on @p context's thread. */
  static void probeAsync(const PeerReachabilityOptions &options, QObject *context, Callback callback);
};

} // namespace deskflow::common::adapters