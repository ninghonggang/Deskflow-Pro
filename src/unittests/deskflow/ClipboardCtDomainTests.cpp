/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/clipboard/ClipboardChangeNotifier.h"
#include "deskflow/clipboard/ClipboardSequence.h"
#include "deskflow/clipboard/ClipboardTransferGate.h"
#include "deskflow/clipboard/TimeWindowEchoPolicy.h"

#include <QTest>

class ClipboardCtDomainTests : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void transferGate_pendingOverridesAndContinues();
  void sequenceSource_monotonicAndRejectStale();
  void changeNotifier_coalescesSameSeqWithinWindow();
  void echoPolicy_suppressesWithinWindowAfterRemoteWrite();
};

void ClipboardCtDomainTests::transferGate_pendingOverridesAndContinues()
{
  deskflow::clipboard::ClipboardTransferGate gate;
  QVERIFY(gate.requestSend(0, 1, "first").has_value());
  QVERIFY(gate.inFlight(0));
  QVERIFY(!gate.requestSend(0, 2, "second").has_value());
  QVERIFY(gate.hasPending(0));
  const auto next = gate.onSendFinished(0);
  QVERIFY(next.has_value());
  QCOMPARE(next->seq, 2u);
  QCOMPARE(next->payload, "second");
}

void ClipboardCtDomainTests::sequenceSource_monotonicAndRejectStale()
{
  deskflow::clipboard::ClipboardSequenceSource src;
  deskflow::clipboard::ClipboardSequenceValidator val;
  QCOMPARE(src.next(0), 1u);
  QCOMPARE(src.next(0), 2u);
  QVERIFY(val.accept(0, 1));
  QVERIFY(val.accept(0, 2));
  QVERIFY(!val.accept(0, 2));
  QVERIFY(!val.accept(0, 1));
}

void ClipboardCtDomainTests::changeNotifier_coalescesSameSeqWithinWindow()
{
  int64_t now = 1000;
  deskflow::clipboard::ClipboardChangeNotifier notifier(
      200, [&now]() { return now; }
  );
  QVERIFY(notifier.shouldNotify(0, 5));
  QVERIFY(!notifier.shouldNotify(0, 5));
  now += 201;
  QVERIFY(notifier.shouldNotify(0, 5));
}

void ClipboardCtDomainTests::echoPolicy_suppressesWithinWindowAfterRemoteWrite()
{
  int64_t now = 5000;
  deskflow::clipboard::TimeWindowEchoPolicy policy(
      500, [&now]() { return now; }
  );
  policy.noteRemoteWrite(0, 10);
  QVERIFY(policy.shouldSuppressGrab(0));
  now += 600;
  QVERIFY(!policy.shouldSuppressGrab(0));
  policy.noteLocalGrab(0);
  policy.noteRemoteWrite(0, 11);
  policy.noteLocalGrab(0);
  QVERIFY(!policy.shouldSuppressGrab(0));
}

QTEST_MAIN(ClipboardCtDomainTests)
#include "ClipboardCtDomainTests.moc"