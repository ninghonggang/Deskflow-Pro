/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "config/ServerConfig.h"
#include "deskflow/mesh/MeshTypes.h"
#include "net/Fingerprint.h"

#include <QString>

namespace deskflow::gui {
class CoreProcess;
} // namespace deskflow::gui

namespace deskflow::gui::ports {
class IMeshOutboundLauncher;
}

namespace deskflow::gui::usecases {

class MeshPeerRediscoveryUseCase;

class SymmetricMeshUseCase
{
public:
  [[nodiscard]] static bool isEnabled();
  /** G2: server mode + peer in layout grid before core start. */
  static void prepareSymmetricStart(deskflow::gui::CoreProcess &coreProcess, ServerConfig &serverConfig);
  [[nodiscard]] static deskflow::mesh::MeshRuntimePlan currentPlan();
  /** When mesh is on, primary core should always listen (server). */
  static void applyPrimaryServerMode(deskflow::gui::CoreProcess &coreProcess);
  /** Writes an isolated ini for the outbound client core instance. */
  [[nodiscard]] static QString writeOutboundClientSettings(const QString &peerHost);
  static void startOutboundIfNeeded(deskflow::gui::CoreProcess &primaryCore,
                                    deskflow::gui::ports::IMeshOutboundLauncher &outbound,
                                    MeshPeerRediscoveryUseCase *peerRediscovery = nullptr);
  static void stopOutbound(deskflow::gui::ports::IMeshOutboundLauncher &outbound);
  /** After peer host changes, force outbound to restart on next startOutboundIfNeeded. */
  static void invalidateOutboundLaunchCache();

  //! Ensures outbound client process is running toward the planned peer (re-dial after drop).
  static void ensureOutboundRunning(deskflow::gui::CoreProcess &primaryCore,
                                    deskflow::gui::ports::IMeshOutboundLauncher &outbound,
                                    MeshPeerRediscoveryUseCase *peerRediscovery = nullptr);

  /**
   * G5 mesh group: auto-trust peer TLS fingerprint (no modal) when group key is configured.
   * @param trustedDbPath @ref Settings::tlsTrustedClientsDb or tlsTrustedServersDb
   */
  [[nodiscard]] static bool tryAutoTrustMeshPeerFingerprint(const Fingerprint &peer, const QString &trustedDbPath);
};

} // namespace deskflow::gui::usecases