/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "MeshPeerDiscoveryHintsTests.h"

#include "gui/usecases/MeshPeerDiscoveryHints.h"

#include <QTest>

using namespace deskflow::gui::usecases;

void MeshPeerDiscoveryHintsTests::splitHostHintTokens_commaSeparated()
{
  const QStringList tokens = splitHostHintTokens(QStringLiteral(" 192.168.0.20 , win-pc , "));
  QCOMPARE(tokens.size(), 2);
  QCOMPARE(tokens.at(0), QStringLiteral("192.168.0.20"));
  QCOMPARE(tokens.at(1), QStringLiteral("win-pc"));
}

void MeshPeerDiscoveryHintsTests::literalIpv4_skipsDnsTokens()
{
  const QStringList tokens{QStringLiteral("192.168.0.20"), QStringLiteral("myhost.local")};
  const auto literals = literalIpv4HintsFromHostTokens(tokens);
  QCOMPARE(literals.size(), 1);
  QCOMPARE(literals.first().toString(), QStringLiteral("192.168.0.20"));
}

void MeshPeerDiscoveryHintsTests::hostnamesNeedingDns_excludesLiterals()
{
  const QStringList tokens =
      splitHostHintTokens(QStringLiteral("192.168.0.20,deskflow-win,10.0.0.5"));
  const auto names = hostnamesNeedingDnsFromHostTokens(tokens);
  QCOMPARE(names.size(), 1);
  QCOMPARE(names.first(), QStringLiteral("deskflow-win"));
}

QTEST_MAIN(MeshPeerDiscoveryHintsTests)