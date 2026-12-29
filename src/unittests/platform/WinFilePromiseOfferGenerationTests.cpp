/*
 * Deskflow-Pro
 */

#include "platform/WinFilePromiseOfferGeneration.h"

#include <QtTest/QtTest>

using deskflow::platform::win::FilePromisePhase;

class WinFilePromiseOfferGenerationTests : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void rejectsStaleGeneration();
  void acceptsWhenGenerationMatchesAndPhaseNormal();
  void rejectsAfterCancelledPhase();
};

void WinFilePromiseOfferGenerationTests::rejectsStaleGeneration()
{
  QVERIFY(!deskflow::platform::win::shouldAcceptFilePromiseOfferInstalled(2, 3, FilePromisePhase::Normal));
}

void WinFilePromiseOfferGenerationTests::acceptsWhenGenerationMatchesAndPhaseNormal()
{
  QVERIFY(deskflow::platform::win::shouldAcceptFilePromiseOfferInstalled(4, 4, FilePromisePhase::Normal));
  QVERIFY(deskflow::platform::win::shouldAcceptFilePromiseOfferInstalled(4, 4, FilePromisePhase::OfferInstalled));
}

void WinFilePromiseOfferGenerationTests::rejectsAfterCancelledPhase()
{
  QVERIFY(!deskflow::platform::win::shouldAcceptFilePromiseOfferInstalled(1, 1, FilePromisePhase::Cancelled));
  QVERIFY(!deskflow::platform::win::shouldAcceptFilePromiseOfferInstalled(1, 1, FilePromisePhase::Failed));
}

QTEST_MAIN(WinFilePromiseOfferGenerationTests)
#include "WinFilePromiseOfferGenerationTests.moc"