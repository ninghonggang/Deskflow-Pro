/*
 * Deskflow-Pro — mesh peer reachability after DHCP / LAN changes
 */

#pragma once

#include <QObject>
#include <QString>

#include <atomic>

namespace deskflow::gui::usecases {

class MeshPeerRediscoveryUseCase : public QObject
{
  Q_OBJECT

public:
  explicit MeshPeerRediscoveryUseCase(QObject *parent = nullptr);

  /**
   * UDP 24801 probe on a worker thread; empty if not found.
   * @note Blocking — call only from a background thread.
   */
  [[nodiscard]] static QString probePeerHostViaDiscoveryOnWorker(bool stalePeerReachability);

  /** Non-blocking; skipped while a previous probe is in flight. */
  void requestRefresh();

  /** LastPeerHost TCP :24800 failed — discovery runs broadcast-first; outbound may defer dial. */
  void notifyPeerReachabilityFailed();
  void clearStalePeerReachability();

  /**
   * Persist peer endpoint when \a screenName matches paired peer.
   * @return true if host changed and settings were saved. Main thread only.
   */
  static bool applyPeerEndpoint(const QString &screenName, const QString &host, quint16 port);

  [[nodiscard]] static bool isExpectedPeerScreen(const QString &screenName);

Q_SIGNALS:
  /** Emitted on the GUI thread after requestRefresh() completes. */
  void refreshFinished(bool settingsChanged);

private:
  void finishRefresh(bool settingsChanged);
  static bool refreshPeerHostFromDiscoveryOnMain(const QString &host);

  std::atomic<bool> m_probeInFlight{false};
  std::atomic<bool> m_stalePeerReachability{false};
};

} // namespace deskflow::gui::usecases