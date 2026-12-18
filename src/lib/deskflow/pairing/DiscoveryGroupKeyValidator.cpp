/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/pairing/DiscoveryGroupKeyValidator.h"

#include <QCryptographicHash>

namespace deskflow::pairing {

QByteArray discoveryProofToken(const QString &groupKey, const QByteArray &nonce)
{
  if (groupKey.isEmpty() || nonce.isEmpty()) {
    return {};
  }
  QCryptographicHash hash(QCryptographicHash::Sha256);
  hash.addData(groupKey.toUtf8());
  hash.addData(nonce);
  const QByteArray digest = hash.result();
  return digest.left(8);
}

bool discoveryProofMatches(const QString &groupKey, const QByteArray &nonce, const QByteArray &token)
{
  if (groupKey.isEmpty()) {
    return token.isEmpty();
  }
  return token == discoveryProofToken(groupKey, nonce);
}

} // namespace deskflow::pairing