/*
 * Deskflow-Pro
 */

#include "gui/pairing/PairingKeyFormat.h"

#include <QtTest/QtTest>

using deskflow::gui::pairing::PairingKeyFormat;

class PairingKeyFormatTests : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void normalize_stripsSpaces()
  {
    QCOMPARE(PairingKeyFormat::normalizeUserKey(QStringLiteral("abcd efgh")), QStringLiteral("ABCDEFGH"));
  }

  void display_insertsGroups()
  {
    const auto normalized = QStringLiteral("ABCDEFGH");
    QCOMPARE(PairingKeyFormat::formatForDisplay(normalized), QStringLiteral("ABCD EFGH"));
  }

  void wellFormed_requiresLength()
  {
    QVERIFY(!PairingKeyFormat::isWellFormed(QStringLiteral("short")));
    const QString longKey(50, QLatin1Char('A'));
    QVERIFY(PairingKeyFormat::isWellFormed(longKey));
  }
};

QTEST_MAIN(PairingKeyFormatTests)
#include "PairingKeyFormatTests.moc"