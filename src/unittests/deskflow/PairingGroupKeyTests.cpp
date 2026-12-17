/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/pairing/PairingGroupKey.h"

#include "common/Settings.h"

#include <QTemporaryDir>
#include <QTest>

class PairingGroupKeyTests : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void readsStoredKey();
};

void PairingGroupKeyTests::readsStoredKey()
{
  QTemporaryDir dir;
  QVERIFY(dir.isValid());
  Settings::setSettingsFile(dir.filePath("t.ini"));
  Settings::setValue(Settings::Pairing::GroupKey, QStringLiteral("abc"));
  QVERIFY(deskflow::pairing::hasConfiguredGroupKey());
  QCOMPARE(deskflow::pairing::normalizedGroupKeyFromSettings(), QStringLiteral("abc"));
}

QTEST_MAIN(PairingGroupKeyTests)
#include "PairingGroupKeyTests.moc"