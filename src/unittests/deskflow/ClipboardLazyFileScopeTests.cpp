/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/clipboard/ClipboardLazyFileScope.h"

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
  QVERIFY(!deskflow::clipboard::ClipboardLazyFileScope::effectiveLazyFileClipboard());
}

void ClipboardLazyFileScopeTests::scopedValueVisibleOnlyWhileActive()
{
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