/*
 * Deskflow-Pro — mesh group auto-trust TLS fingerprints (GUI port, MB-C3)
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "net/Fingerprint.h"

#include <QString>

namespace deskflow::gui::ports {

class IPeerTlsTrustPort
{
public:
  virtual ~IPeerTlsTrustPort() = default;

  /**
   * When mesh group + TLS check peers: add fingerprint to trust DB without modal.
   * @return true if peer is trusted after call (already trusted or newly added).
   */
  [[nodiscard]] virtual bool tryAutoTrustMeshPeerFingerprint(
      const Fingerprint &peer, const QString &trustedDbPath, bool meshEnabled
  ) = 0;
};

class MeshPeerTlsTrustPort final : public IPeerTlsTrustPort
{
public:
  [[nodiscard]] bool tryAutoTrustMeshPeerFingerprint(
      const Fingerprint &peer, const QString &trustedDbPath, bool meshEnabled
  ) override;
};

[[nodiscard]] IPeerTlsTrustPort &peerTlsTrustPort();

} // namespace deskflow::gui::ports