/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/clipboard/ClipboardTransferGate.h"

#include <utility>

namespace deskflow::clipboard {

std::optional<ClipboardTransferJob> ClipboardTransferGate::requestSend(
    ClipboardID lane, uint32_t seq, std::string payload
)
{
  if (lane >= kClipboardEnd) {
    return std::nullopt;
  }
  ClipboardTransferJob job{lane, seq, std::move(payload)};
  LaneState &state = m_lanes[lane];
  if (!state.inFlight) {
    state.inFlight = true;
    state.active = job;
    return job;
  }
  state.pending = std::move(job);
  return std::nullopt;
}

std::optional<ClipboardTransferJob> ClipboardTransferGate::onSendFinished(ClipboardID lane)
{
  if (lane >= kClipboardEnd) {
    return std::nullopt;
  }
  LaneState &state = m_lanes[lane];
  state.inFlight = false;
  state.active.reset();
  if (state.pending) {
    ClipboardTransferJob next = std::move(*state.pending);
    state.pending.reset();
    state.inFlight = true;
    state.active = next;
    return next;
  }
  return std::nullopt;
}

bool ClipboardTransferGate::inFlight(ClipboardID lane) const
{
  return lane < kClipboardEnd && m_lanes[lane].inFlight;
}

bool ClipboardTransferGate::hasPending(ClipboardID lane) const
{
  return lane < kClipboardEnd && m_lanes[lane].pending.has_value();
}

void ClipboardTransferGate::reset()
{
  for (LaneState &state : m_lanes) {
    state = {};
  }
}

} // namespace deskflow::clipboard