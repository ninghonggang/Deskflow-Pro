/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/clipboard/TimeWindowEchoPolicy.h"

#include <algorithm>

namespace deskflow::clipboard {

int64_t TimeWindowEchoPolicy::defaultClockMs()
{
  return std::chrono::duration_cast<std::chrono::milliseconds>(
             std::chrono::steady_clock::now().time_since_epoch()
         )
      .count();
}

TimeWindowEchoPolicy::TimeWindowEchoPolicy(int64_t windowMs, Clock clock)
    : m_windowMs(windowMs),
      m_clock(clock ? std::move(clock) : defaultClockMs)
{
  m_suppressUntilMs.fill(0);
  m_lastRemoteSeq.fill(0);
}

void TimeWindowEchoPolicy::noteRemoteWrite(ClipboardID id, uint32_t seq)
{
  if (id >= kClipboardEnd) {
    return;
  }
  m_lastRemoteSeq[id] = seq;
  const int64_t now = m_clock();
  m_suppressUntilMs[id] = now + m_windowMs;
}

bool TimeWindowEchoPolicy::shouldSuppressGrab(ClipboardID id) const
{
  if (id >= kClipboardEnd) {
    return false;
  }
  return m_clock() < m_suppressUntilMs[id];
}

void TimeWindowEchoPolicy::noteLocalGrab(ClipboardID id)
{
  if (id >= kClipboardEnd) {
    return;
  }
  m_suppressUntilMs[id] = 0;
}

} // namespace deskflow::clipboard