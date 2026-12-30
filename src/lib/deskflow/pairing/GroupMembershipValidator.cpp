/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/pairing/IGroupMembershipValidator.h"

#include "deskflow/pairing/DiscoveryGroupKeyValidator.h"
#include "deskflow/pairing/PairingGroupKey.h"

namespace deskflow::pairing {

bool DiscoveryGroupKeyMembershipValidator::hasConfiguredGroupKey() const
{
  return deskflow::pairing::hasConfiguredGroupKey();
}

QByteArray DiscoveryGroupKeyMembershipValidator::discoveryProofToken(
    const QString &groupKey, const QByteArray &nonce
) const
{
  return deskflow::pairing::discoveryProofToken(groupKey, nonce);
}

bool DiscoveryGroupKeyMembershipValidator::discoveryProofMatches(
    const QString &groupKey, const QByteArray &nonce, const QByteArray &token
) const
{
  return deskflow::pairing::discoveryProofMatches(groupKey, nonce, token);
}

const IGroupMembershipValidator &groupMembershipValidator()
{
  static DiscoveryGroupKeyMembershipValidator kValidator;
  return kValidator;
}

} // namespace deskflow::pairing