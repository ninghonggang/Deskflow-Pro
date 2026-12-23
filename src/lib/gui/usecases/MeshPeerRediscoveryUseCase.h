/*
 * Deskflow-Pro — mesh peer reachability after DHCP / LAN changes
 */

#pragma once

#include <QString>

namespace deskflow::gui::usecases {

class MeshPeerRediscoveryUseCase
{
public:
  /** UDP 24801 probe using local screen name; empty if not found. */
  [[nodiscard]] static QString probePeerHostViaDiscovery();
  /**
   * Persist peer endpoint when \a screenName matches paired peer.
   * @return true if host changed and settings were saved.
   */
  static bool applyPeerEndpoint(const QString &screenName, const QString &host, quint16 port);
  /** Active UDP probe + persist when paired peer screen is known. */
  static bool refreshPeerHostFromDiscovery();
  [[nodiscard]] static bool isExpectedPeerScreen(const QString &screenName);
};

} // namespace deskflow::gui::usecases