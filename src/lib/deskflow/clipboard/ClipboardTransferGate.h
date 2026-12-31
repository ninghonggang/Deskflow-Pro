/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/ClipboardTypes.h"

#include <array>
#include <cstdint>
#include <optional>
#include <string>

namespace deskflow::clipboard {

struct ClipboardTransferJob
{
  ClipboardID lane = 0;
  uint32_t seq = 0;
  std::string payload;
};

class ClipboardTransferGate
{
public:
  /// Immediate send job, or nullopt if queued as latest pending behind in-flight lane.
  std::optional<ClipboardTransferJob> requestSend(ClipboardID lane, uint32_t seq, std::string payload);
  std::optional<ClipboardTransferJob> onSendFinished(ClipboardID lane);
  [[nodiscard]] bool inFlight(ClipboardID lane) const;
  [[nodiscard]] bool hasPending(ClipboardID lane) const;
  void reset();

private:
  struct LaneState
  {
    bool inFlight = false;
    std::optional<ClipboardTransferJob> pending;
    std::optional<ClipboardTransferJob> active;
  };

  std::array<LaneState, kClipboardEnd> m_lanes{};
};

} // namespace deskflow::clipboard