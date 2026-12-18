/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "common/adapters/QtLocalAddressProbe.h"

#include <QHostAddress>
#include <QNetworkInterface>

namespace deskflow::common::adapters {

bool QtLocalAddressProbe::isLocalHost(const QString &host) const
{
  const QString trimmed = host.trimmed();
  if (trimmed.isEmpty()) {
    return true;
  }
  const QString lower = trimmed.toLower();
  if (lower == QLatin1String("localhost") || lower.startsWith(QLatin1String("127."))) {
    return true;
  }
  const QHostAddress addr(trimmed);
  if (!addr.isNull() && addr.isLoopback()) {
    return true;
  }
  if (!addr.isNull()) {
    for (const auto &local : QNetworkInterface::allAddresses()) {
      if (local == addr) {
        return true;
      }
    }
  }
  return false;
}

} // namespace deskflow::common::adapters