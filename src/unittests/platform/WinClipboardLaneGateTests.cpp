/*
 * Deskflow-Pro
 */

#include "platform/WinClipboardLaneGate.h"

#include <QtTest/QtTest>

class WinClipboardLaneGateTests : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void sameSeq_placeholder_ignoresEmptySnapshot();
  void newSeq_allowsReadDespiteActiveOffer();
  void eagerImageSnapshot_notDiscardedWhenOfferActive();
  void placeholderRead_discardedOnlyAtOfferSeq();
};

void WinClipboardLaneGateTests::sameSeq_placeholder_ignoresEmptySnapshot()
{
  QVERIFY(deskflow::platform::win::shouldIgnoreEmptySnapshotForFileOffer(true, 100, 100, 4, false));
}

void WinClipboardLaneGateTests::newSeq_allowsReadDespiteActiveOffer()
{
  QVERIFY(!deskflow::platform::win::shouldIgnoreEmptySnapshotForFileOffer(true, 100, 101, 4, false));
}

void WinClipboardLaneGateTests::eagerImageSnapshot_notDiscardedWhenOfferActive()
{
  const size_t imageMarshalled = 4096;
  QVERIFY(!deskflow::platform::win::shouldDiscardBackgroundReadForFilePromise(true, 100, 101, imageMarshalled, false));
}

void WinClipboardLaneGateTests::placeholderRead_discardedOnlyAtOfferSeq()
{
  QVERIFY(deskflow::platform::win::shouldDiscardBackgroundReadForFilePromise(true, 100, 100, 4, false));
  QVERIFY(!deskflow::platform::win::shouldDiscardBackgroundReadForFilePromise(true, 100, 99, 4, false));
}

QTEST_MAIN(WinClipboardLaneGateTests)
#include "WinClipboardLaneGateTests.moc"