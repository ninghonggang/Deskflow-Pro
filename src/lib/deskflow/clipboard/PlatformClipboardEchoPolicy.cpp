/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/clipboard/PlatformClipboardEchoPolicy.h"

namespace deskflow::clipboard {

void PlatformClipboardEchoPolicy::noteRemoteWrite(ClipboardID id, uint32_t seq)
{
  m_window.noteRemoteWrite(id, seq);
}

bool PlatformClipboardEchoPolicy::shouldSuppressGrab(ClipboardID id) const
{
  return m_window.shouldSuppressGrab(id);
}

void PlatformClipboardEchoPolicy::noteLocalGrab(ClipboardID id)
{
  m_window.noteLocalGrab(id);
}

std::unique_ptr<IClipboardEchoPolicy> makeProcessClipboardEchoPolicy()
{
  return std::make_unique<PlatformClipboardEchoPolicy>();
}

} // namespace deskflow::clipboard