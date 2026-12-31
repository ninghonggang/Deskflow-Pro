/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/clipboard/PlatformClipboardEchoPolicy.h"

#if defined(WIN32)
#include "platform/MSWindowsClipboard.h"
#endif

namespace deskflow::clipboard {

PlatformClipboardEchoPolicy::PlatformClipboardEchoPolicy(OwnedByDeskflowFn ownedByDeskflow)
    : m_ownedByDeskflow(std::move(ownedByDeskflow))
{
}

void PlatformClipboardEchoPolicy::noteRemoteWrite(ClipboardID id, uint32_t seq)
{
  m_window.noteRemoteWrite(id, seq);
}

bool PlatformClipboardEchoPolicy::shouldSuppressGrab(ClipboardID id) const
{
  if (m_window.shouldSuppressGrab(id)) {
    return true;
  }
  if (m_ownedByDeskflow && m_ownedByDeskflow()) {
    return true;
  }
#if defined(WIN32)
  if (MSWindowsClipboard::isOwnedByDeskflow()) {
    return true;
  }
#endif
  return false;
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