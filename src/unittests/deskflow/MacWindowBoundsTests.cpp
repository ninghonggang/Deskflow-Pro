/*
 * Deskflow-Pro
 */

#include "deskflow/input/MacWindowBounds.h"

#include <QtTest/QtTest>

class MacWindowBoundsTests : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void cgTopYToCocoaOriginY_conversion();
};

void MacWindowBoundsTests::cgTopYToCocoaOriginY_conversion()
{
  const double globalMaxY = 1440.0;
  const double cgY = 100.0;
  const double height = 800.0;
  const double cocoaY = deskflow::input::cgTopYToCocoaOriginY(cgY, height, globalMaxY);
  QCOMPARE(cocoaY, 540.0);
  QCOMPARE(cgY + height + cocoaY, globalMaxY);
}

QTEST_MAIN(MacWindowBoundsTests)
#include "MacWindowBoundsTests.moc"