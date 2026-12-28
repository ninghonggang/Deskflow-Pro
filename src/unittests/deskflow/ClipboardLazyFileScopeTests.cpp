/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/clipboard/ClipboardLazyFileScope.h"
#include "deskflow/clipboard/ClipboardOrchestrator.h"

#include <QtTest>

class ClipboardLazyFileScopeTests : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void defaultsFalseWithoutScope();
  void scopedValueVisibleOnlyWhileActive();
};

void ClipboardLazyFileScopeTests::defaultsFalseWithoutScope()
{
  deskflow::clipboard::ClipboardOrchestrator::syncClientLazyFileClipboard(false, 0);
  QVERIFY(!deskflow::clipboard::ClipboardLazyFileScope::effectiveLazyFileClipboard());
}

void ClipboardLazyFileScopeTests::scopedValueVisibleOnlyWhileActive()
{
  deskflow::clipboard::ClipboardOrchestrator::syncClientLazyFileClipboard(false, 0);
  {
    const deskflow::clipboard::ClipboardLazyFileScope scope(true);
    QVERIFY(deskflow::clipboard::ClipboardLazyFileScope::effectiveLazyFileClipboard());
  }
  QVERIFY(!deskflow::clipboard::ClipboardLazyFileScope::effectiveLazyFileClipboard());

  {
    const deskflow::clipboard::ClipboardLazyFileScope scope(false);
    QVERIFY(!deskflow::clipboard::ClipboardLazyFileScope::effectiveLazyFileClipboard());
  }
}

QTEST_MAIN(ClipboardLazyFileScopeTests)
#include "ClipboardLazyFileScopeTests.moc"