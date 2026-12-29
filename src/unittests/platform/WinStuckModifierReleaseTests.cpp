/*
 * Deskflow-Pro
 */

#include "platform/WinStuckModifierRelease.h"

#include <QtTest/QtTest>

class WinStuckModifierReleaseTests : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void skipsUserHeldModifier();
  void releasesSyntheticWhenOsDown();
};

void WinStuckModifierReleaseTests::skipsUserHeldModifier()
{
  QVERIFY(!deskflow::platform::win::shouldForceReleaseStuckModifier(0, true));
}

void WinStuckModifierReleaseTests::releasesSyntheticWhenOsDown()
{
  QVERIFY(deskflow::platform::win::shouldForceReleaseStuckModifier(1, true));
  QVERIFY(!deskflow::platform::win::shouldForceReleaseStuckModifier(1, false));
}

QTEST_MAIN(WinStuckModifierReleaseTests)
#include "WinStuckModifierReleaseTests.moc"