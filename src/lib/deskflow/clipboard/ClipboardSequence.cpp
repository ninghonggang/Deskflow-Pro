/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/clipboard/ClipboardSequence.h"

#include <algorithm>

namespace deskflow::clipboard {

uint32_t ClipboardSequenceSource::next(ClipboardID lane)
{
  if (lane >= kClipboardEnd) {
    return 0;
  }
  return ++m_seq[lane];
}

uint32_t ClipboardSequenceSource::current(ClipboardID lane) const
{
  return lane < kClipboardEnd ? m_seq[lane] : 0;
}

void ClipboardSequenceSource::adopt(ClipboardID lane, uint32_t seq)
{
  if (lane >= kClipboardEnd) {
    return;
  }
  m_seq[lane] = std::max(m_seq[lane], seq);
}

bool ClipboardSequenceValidator::accept(ClipboardID lane, uint32_t seq)
{
  if (lane >= kClipboardEnd) {
    return false;
  }
  const int32_t delta = static_cast<int32_t>(seq - m_last[lane]);
  if (delta <= 0) {
    return false;
  }
  m_last[lane] = seq;
  return true;
}

void ClipboardSequenceValidator::reset()
{
  m_last.fill(0);
}

} // namespace deskflow::clipboard