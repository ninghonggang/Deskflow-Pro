/*
 * Deskflow-Pro
 */

#include "platform/WinFileRenderPolicy.h"

#include <QtTest/QtTest>

class WinFileRenderPolicyTests : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void setClipboardData_requiresRenderFormatOrOpenClipboard();
  void deferRenderWhileStagingInFlight();
};

void WinFileRenderPolicyTests::setClipboardData_requiresRenderFormatOrOpenClipboard()
{
  QVERIFY(deskflow::platform::win::maySetClipboardDataForDelayedFileRender(true, false));
  QVERIFY(deskflow::platform::win::maySetClipboardDataForDelayedFileRender(false, true));
  QVERIFY(!deskflow::platform::win::maySetClipboardDataForDelayedFileRender(false, false));
}

void WinFileRenderPolicyTests::deferRenderWhileStagingInFlight()
{
  QVERIFY(deskflow::platform::win::shouldDeferDelayedRenderUntilStagingReady(false));
  QVERIFY(!deskflow::platform::win::shouldDeferDelayedRenderUntilStagingReady(true));
}

QTEST_MAIN(WinFileRenderPolicyTests)
#include "WinFileRenderPolicyTests.moc"