/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "common/adapters/MeshPeerDiscoveryDnsResolve.h"

#include <QHostInfo>
#include <QSet>

namespace deskflow::common::adapters {

QList<QHostAddress> resolveIpv4ForHostnames(const QStringList &hostnames)
{
  QSet<QHostAddress> uniq;
  for (const QString &hostname : hostnames) {
    if (hostname.isEmpty()) {
      continue;
    }
    const QHostInfo info = QHostInfo::fromName(hostname);
    for (const QHostAddress &addr : info.addresses()) {
      if (addr.protocol() == QAbstractSocket::IPv4Protocol) {
        uniq.insert(addr);
      }
    }
  }
  return uniq.values();
}

} // namespace deskflow::common::adapters