/*
 * Deskflow-Pro — mesh group key / discovery proof (pairing domain port, MB-D3)
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include <QByteArray>
#include <QString>

namespace deskflow::pairing {

class IGroupMembershipValidator
{
public:
  virtual ~IGroupMembershipValidator() = default;

  [[nodiscard]] virtual bool hasConfiguredGroupKey() const = 0;
  [[nodiscard]] virtual QByteArray discoveryProofToken(const QString &groupKey, const QByteArray &nonce) const = 0;
  [[nodiscard]] virtual bool discoveryProofMatches(
      const QString &groupKey, const QByteArray &nonce, const QByteArray &token
  ) const = 0;
};

class DiscoveryGroupKeyMembershipValidator final : public IGroupMembershipValidator
{
public:
  [[nodiscard]] bool hasConfiguredGroupKey() const override;
  [[nodiscard]] QByteArray discoveryProofToken(const QString &groupKey, const QByteArray &nonce) const override;
  [[nodiscard]] bool discoveryProofMatches(
      const QString &groupKey, const QByteArray &nonce, const QByteArray &token
  ) const override;
};

[[nodiscard]] const IGroupMembershipValidator &groupMembershipValidator();

} // namespace deskflow::pairing