/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "common/adapters/PeerReachabilityProbe.h"

#include <QAbstractSocket>
#include <QPointer>
#include <QProcess>
#include <QThreadPool>
#include <QTcpSocket>
#include <QTimer>

namespace deskflow::common::adapters {

namespace {

bool icmpPing(const QString &host, int timeoutMs)
{
  if (host.isEmpty()) {
    return false;
  }

  QProcess proc;
#if defined(Q_OS_WIN)
  proc.setProgram(QStringLiteral("ping"));
  proc.setArguments(
      {QStringLiteral("-n"), QStringLiteral("1"), QStringLiteral("-w"), QString::number(qMax(timeoutMs, 500)), host}
  );
#else
  proc.setProgram(QStringLiteral("ping"));
  const int waitSec = qMax(1, (timeoutMs + 999) / 1000);
  proc.setArguments({QStringLiteral("-c"), QStringLiteral("1"), QStringLiteral("-W"), QString::number(waitSec), host});
#endif
  proc.start();
  if (!proc.waitForFinished(timeoutMs + 800)) {
    proc.kill();
    proc.waitForFinished(300);
    return false;
  }
  return proc.exitStatus() == QProcess::NormalExit && proc.exitCode() == 0;
}

bool tcpConnect(const QString &host, quint16 port, int timeoutMs)
{
  if (host.isEmpty() || port == 0) {
    return false;
  }
  QTcpSocket socket;
  socket.connectToHost(host, port);
  return socket.waitForConnected(qMax(timeoutMs, 200));
}

} // namespace

PeerReachabilityResult PeerReachabilityProbe::probeBlocking(const PeerReachabilityOptions &options)
{
  PeerReachabilityResult result;

  if (!options.usePlainTcpProbe) {
    if (options.tryPing) {
      result.pingAttempted = true;
      result.pingOk = icmpPing(options.host, options.pingTimeoutMs);
    }
    result.tcpOk = true;
    result.reachable = true;
    return result;
  }

  if (options.tryPing) {
    result.pingAttempted = true;
    result.pingOk = icmpPing(options.host, options.pingTimeoutMs);
    if (result.pingOk) {
      result.tcpOk = tcpConnect(options.host, options.port, options.tcpTimeoutMs);
    } else {
      // ICMP blocked or host down — still try TCP (common on LAN with firewall).
      result.tcpOk = tcpConnect(options.host, options.port, options.tcpTimeoutMs);
    }
  } else {
    result.tcpOk = tcpConnect(options.host, options.port, options.tcpTimeoutMs);
  }

  result.reachable = result.tcpOk;
  return result;
}

void PeerReachabilityProbe::probeAsync(const PeerReachabilityOptions &options, QObject *context, Callback callback)
{
  if (!context || !callback) {
    return;
  }

  QPointer<QObject> guard(context);
  QThreadPool::globalInstance()->start([options, guard, callback = std::move(callback)]() {
    const PeerReachabilityResult result = probeBlocking(options);
    QTimer::singleShot(0, guard.data(), [callback, result] {
      if (callback) {
        callback(result);
      }
    });
  });
}

} // namespace deskflow::common::adapters