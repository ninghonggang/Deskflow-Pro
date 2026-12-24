/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/connection/ITlsPeerAuthenticator.h"

#include "base/Log.h"
#include "net/FingerprintDatabase.h"
#include "deskflow/ipc/CoreIpc.h"
#include "deskflow/pairing/PairingGroupKey.h"
#include "net/SecureUtils.h"

#include <QCryptographicHash>
#include <QFile>

#include <openssl/ssl.h>
#include <openssl/x509.h>

namespace deskflow::connection {

const ITlsPeerAuthenticator &defaultTlsPeerAuthenticator()
{
  static FingerprintTlsPeerAuthenticator authenticator;
  return authenticator;
}

bool FingerprintTlsPeerAuthenticator::verifyPeerFingerprint(SSL *ssl, const QString &trustedFingerprintsPath) const
{
  if (ssl == nullptr) {
    return false;
  }

  const auto cert = SSL_get_peer_certificate(ssl);
  const auto sha256 = deskflow::sslCertFingerprint(cert, QCryptographicHash::Sha256);

  if (cert != nullptr) {
    X509_free(cert);
  }

  if (!sha256.isValid()) {
    return false;
  }

  const auto fingerprint = deskflow::formatSSLFingerprint(sha256.data, false);
  LOG_DEBUG("peer fingerprint: %s", qPrintable(fingerprint));
  ipcSendToClient("peerFingerprint", fingerprint);

  if (deskflow::pairing::meshGroupKeyTrustsPeerCertificate()) {
    LOG_INFO("mesh group key: trusting peer tls certificate");
    return true;
  }

  QFile file(trustedFingerprintsPath);

  FingerprintDatabase db;
  db.read(trustedFingerprintsPath);
  const bool emptyDB = db.fingerprints().empty();

  if (file.exists() && emptyDB) {
    LOG_ERR("failed to open trusted fingerprints file: %s", qPrintable(trustedFingerprintsPath));
    return false;
  }

  if (!emptyDB) {
    LOG_DEBUG(
        "read %d fingerprint(s) from file: %s", db.fingerprints().size(), qPrintable(trustedFingerprintsPath)
    );
  }

  if (!db.isTrusted(sha256)) {
    LOG_WARN("fingerprint does not match trusted fingerprint");
    return false;
  }

  LOG_DEBUG("fingerprint matches trusted fingerprint");
  return true;
}

} // namespace deskflow::connection