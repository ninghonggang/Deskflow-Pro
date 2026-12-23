/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "usecases/MeshPeerDiscoveryHints.h"

#include <QSet>

namespace deskflow::gui::usecases {

QStringList splitHostHintTokens(const QString &hostsField)
{
  QStringList out;
  for (const QString &part : hostsField.split(QLatin1Char(','), Qt::SkipEmptyParts)) {
    const QString h = part.trimmed();
    if (!h.isEmpty()) {
      out.append(h);
    }
  }
  return out;
}

QList<QHostAddress> literalIpv4HintsFromHostTokens(const QStringList &hostTokens)
{
  QSet<QHostAddress> uniq;
  for (const QString &h : hostTokens) {
    if (h.isEmpty()) {
      continue;
    }
    QHostAddress addr(h);
    if (addr.protocol() == QAbstractSocket::IPv4Protocol) {
      uniq.insert(addr);
    }
  }
  return uniq.values();
}

QStringList hostnamesNeedingDnsFromHostTokens(const QStringList &hostTokens)
{
  QStringList names;
  for (const QString &h : hostTokens) {
    if (h.isEmpty()) {
      continue;
    }
    QHostAddress addr(h);
    if (addr.protocol() == QAbstractSocket::IPv4Protocol) {
      continue;
    }
    names.append(h);
  }
  return names;
}

} // namespace deskflow::gui::usecases