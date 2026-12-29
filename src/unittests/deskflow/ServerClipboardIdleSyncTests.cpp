/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "server/ServerClipboardIdleSync.h"

#include <QtTest/QtTest>

class ServerClipboardIdleSyncTests : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void rescheduleWhenCancelledPendingTimer();
  void noRescheduleWhenNoTimer();
};

void ServerClipboardIdleSyncTests::rescheduleWhenCancelledPendingTimer()
{
  QCOMPARE(deskflow::server::clipboardIdleSyncShouldRescheduleAfterPasteNotify(true), true);
}

void ServerClipboardIdleSyncTests::noRescheduleWhenNoTimer()
{
  QCOMPARE(deskflow::server::clipboardIdleSyncShouldRescheduleAfterPasteNotify(false), false);
}

QTEST_MAIN(ServerClipboardIdleSyncTests)
#include "ServerClipboardIdleSyncTests.moc"