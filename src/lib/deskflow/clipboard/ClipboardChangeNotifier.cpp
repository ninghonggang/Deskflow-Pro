/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/clipboard/ClipboardChangeNotifier.h"

namespace deskflow::clipboard {

int64_t ClipboardChangeNotifier::steadyClockMs()
{
  return std::chrono::duration_cast<std::chrono::milliseconds>(
             std::chrono::steady_clock::now().time_since_epoch()
         )
      .count();
}

ClipboardChangeNotifier::ClipboardChangeNotifier(uint32_t windowMs, Clock clock)
    : m_windowMs(windowMs),
      m_clock(clock ? std::move(clock) : steadyClockMs)
{
}

bool ClipboardChangeNotifier::shouldNotify(ClipboardID lane, uint32_t seq)
{
  if (lane >= kClipboardEnd) {
    return false;
  }
  const int64_t now = m_clock();
  Entry &entry = m_entries[lane];
  if (entry.seq != seq) {
    entry.seq = seq;
    entry.firstMs = now;
    return true;
  }
  if (now - entry.firstMs >= static_cast<int64_t>(m_windowMs)) {
    entry.firstMs = now;
    return true;
  }
  return false;
}

void ClipboardChangeNotifier::reset()
{
  m_entries.fill({});
}

} // namespace deskflow::clipboard