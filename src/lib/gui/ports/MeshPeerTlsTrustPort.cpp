/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "ports/IPeerTlsTrustPort.h"

#include "ports/IMeshOutboundSettingsWriter.h"
#include "common/Settings.h"
#include "net/FingerprintDatabase.h"

namespace deskflow::gui::ports {

bool MeshPeerTlsTrustPort::tryAutoTrustMeshPeerFingerprint(
    const Fingerprint &peer, const QString &trustedDbPath, const bool meshEnabled
)
{
  if (!meshEnabled || trustedDbPath.isEmpty() || !peer.isValid()) {
    return false;
  }
  if (Settings::value(Settings::Pairing::GroupKey).toString().trimmed().isEmpty()) {
    return false;
  }
  if (!Settings::value(Settings::Security::TlsEnabled).toBool() ||
      !Settings::value(Settings::Security::CheckPeers).toBool()) {
    return false;
  }

  FingerprintDatabase db;
  db.read(trustedDbPath);
  if (db.isTrusted(peer)) {
    return true;
  }

  db.addTrusted(peer);
  if (!db.write(trustedDbPath)) {
    qWarning("mesh TLS: unable to write peer fingerprint to %s", qPrintable(trustedDbPath));
    return false;
  }

  if (trustedDbPath == Settings::tlsTrustedClientsDb()) {
    meshOutboundSettingsWriter().syncTlsMaterialToOutboundSession();
  }
  qInfo("mesh TLS: auto-trusted peer fingerprint (group key)");
  return true;
}

IPeerTlsTrustPort &peerTlsTrustPort()
{
  static MeshPeerTlsTrustPort kPort;
  return kPort;
}

} // namespace deskflow::gui::ports