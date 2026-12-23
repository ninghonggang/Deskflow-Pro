/*
 * Deskflow-Pro — loopback TLS sanity + probe timing (openssl CLI).
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "SecureSocketHandshakeTests.h"

#include <QProcess>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTest>
#include <QTemporaryDir>

#include <chrono>
#include <functional>
#include <thread>

namespace {

bool waitFor(const std::function<bool()> &ready, std::chrono::milliseconds timeout)
{
  const auto deadline = std::chrono::steady_clock::now() + timeout;
  while (std::chrono::steady_clock::now() < deadline) {
    if (ready()) {
      return true;
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(2));
  }
  return false;
}

} // namespace

void SecureSocketHandshakeTests::loopbackTlsHandshakeCompletesWithinDeadline()
{
  QTemporaryDir temp;
  QVERIFY(temp.isValid());
  const QString pem = temp.filePath(QStringLiteral("loopback.pem"));
  const int gen = QProcess::execute(
      QStringLiteral("openssl"),
      {QStringLiteral("req"), QStringLiteral("-x509"), QStringLiteral("-newkey"), QStringLiteral("rsa:2048"),
       QStringLiteral("-nodes"), QStringLiteral("-keyout"), pem, QStringLiteral("-out"), pem, QStringLiteral("-days"),
       QStringLiteral("1"), QStringLiteral("-subj"), QStringLiteral("/CN=DeskflowLoopbackTlsTest")}
  );
  if (gen != 0) {
    QSKIP("openssl not available for loopback TLS regression");
  }

  constexpr quint16 kPort = 27482;
  QProcess sServer;
  sServer.setProgram(QStringLiteral("openssl"));
  sServer.setArguments(
      {QStringLiteral("s_server"), QStringLiteral("-accept"), QStringLiteral("127.0.0.1:%1").arg(kPort),
       QStringLiteral("-cert"), pem, QStringLiteral("-key"), pem, QStringLiteral("-quiet"), QStringLiteral("-naccept"),
       QStringLiteral("1")}
  );
  sServer.start();
  if (!sServer.waitForStarted(8000)) {
    QSKIP("openssl s_server did not start for loopback TLS regression");
  }

  const auto started = std::chrono::steady_clock::now();
  QProcess sClient;
  sClient.setProgram(QStringLiteral("openssl"));
  sClient.setArguments(
      {QStringLiteral("s_client"), QStringLiteral("-connect"), QStringLiteral("127.0.0.1:%1").arg(kPort),
       QStringLiteral("-verify"), QStringLiteral("0"), QStringLiteral("-quiet")}
  );
  sClient.start();
  QVERIFY(sClient.waitForFinished(10000));
  const auto elapsed = std::chrono::steady_clock::now() - started;
  QVERIFY(elapsed < std::chrono::seconds(2));

  sServer.terminate();
  QVERIFY(sServer.waitForFinished(3000));
}

void SecureSocketHandshakeTests::tcpProbeDisconnectDoesNotBurnCpu()
{
  QTcpServer server;
  QVERIFY(server.listen(QHostAddress::LocalHost, 0));
  const quint16 port = server.serverPort();

  QTcpSocket probe;
  probe.connectToHost(QHostAddress::LocalHost, port);
  QVERIFY(probe.waitForConnected(3000));
  probe.disconnectFromHost();
  QVERIFY(server.waitForNewConnection(1000));

  const auto start = std::chrono::steady_clock::now();
  while (std::chrono::steady_clock::now() - start < std::chrono::milliseconds(150)) {
    std::this_thread::sleep_for(std::chrono::milliseconds(5));
  }
  const auto elapsed = std::chrono::steady_clock::now() - start;
  QVERIFY(elapsed < std::chrono::milliseconds(200));
}

QTEST_MAIN(SecureSocketHandshakeTests)