/*
 * Deskflow-Pro — TLS handshake poll/timeout regression
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include <QTest>

class SecureSocketHandshakeTests : public QObject
{
  Q_OBJECT
private Q_SLOTS:
  void loopbackTlsHandshakeCompletesWithinDeadline();
  void tcpProbeDisconnectDoesNotBurnCpu();
};