/*
 * Deskflow-Pro — TLS fingerprint verification port (MB-C3)
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include <QString>

using SSL = struct ssl_st;

namespace deskflow::connection {

class ITlsPeerAuthenticator
{
public:
  virtual ~ITlsPeerAuthenticator() = default;
  [[nodiscard]] virtual bool verifyPeerFingerprint(SSL *ssl, const QString &trustedFingerprintsPath) const = 0;
};

/** Trusted-db fingerprint check shared by @ref SecureSocket. */
class FingerprintTlsPeerAuthenticator final : public ITlsPeerAuthenticator
{
public:
  [[nodiscard]] bool verifyPeerFingerprint(SSL *ssl, const QString &trustedFingerprintsPath) const override;
};

[[nodiscard]] const ITlsPeerAuthenticator &defaultTlsPeerAuthenticator();

} // namespace deskflow::connection