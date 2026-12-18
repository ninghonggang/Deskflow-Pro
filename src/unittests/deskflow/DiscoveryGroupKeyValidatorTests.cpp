/*
 * Deskflow-Pro
 */

#include "deskflow/pairing/DiscoveryGroupKeyValidator.h"

#include <QtTest/QtTest>

class DiscoveryGroupKeyValidatorTests : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void proofRoundTrip();
  void emptyKeyAllowsEmptyProof();
};

void DiscoveryGroupKeyValidatorTests::proofRoundTrip()
{
  const QByteArray nonce = "11111111-1111-1111-1111-111111111111";
  const auto token = deskflow::pairing::discoveryProofToken(QStringLiteral("secret-group"), nonce);
  QVERIFY(deskflow::pairing::discoveryProofMatches(QStringLiteral("secret-group"), nonce, token));
}

void DiscoveryGroupKeyValidatorTests::emptyKeyAllowsEmptyProof()
{
  const QByteArray nonce = "x";
  QVERIFY(deskflow::pairing::discoveryProofMatches(QString(), nonce, QByteArray()));
}

QTEST_MAIN(DiscoveryGroupKeyValidatorTests)
#include "DiscoveryGroupKeyValidatorTests.moc"