/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include <QObject>

class MeshPeerDiscoveryHintsTests : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void splitHostHintTokens_commaSeparated();
  void literalIpv4_skipsDnsTokens();
  void hostnamesNeedingDns_excludesLiterals();
};