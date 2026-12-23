/*
 * Deskflow-Pro — connection summary for main window (no socket logic)
 */

#pragma once

#include "common/Enums.h"

class QLabel;

namespace deskflow::gui::usecases {

struct ConnectionDashboardViewModel
{
  deskflow::core::ConnectionState state = deskflow::core::ConnectionState::Disconnected;
  bool tlsEnabled = false;
  bool coreRunning = false;
  int connectedPeerCount = 0;
  /** Symmetric mesh: primary server listen + secondary outbound client dial. */
  bool symmetricMesh = false;
  bool meshOutboundRunning = false;
  bool meshOutboundConnected = false;
};

class ConnectionDashboardUseCase
{
public:
  static void apply(QLabel *badge, const ConnectionDashboardViewModel &model);
  /** Pro badge line for symmetric mesh (inbound primary + outbound dial). */
  [[nodiscard]] static QString symmetricSummaryLine(const ConnectionDashboardViewModel &model);
};

} // namespace deskflow::gui::usecases