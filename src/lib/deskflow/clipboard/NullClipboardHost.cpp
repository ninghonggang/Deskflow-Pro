/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/clipboard/NullClipboardHost.h"

#include "deskflow/FileClipboard.h"

#include <climits>

namespace deskflow::clipboard {

ServerClipboardSlot NullClipboardHost::clipboardSlot(ClipboardID /*id*/)
{
  return ServerClipboardSlot{
      m_dummyClipboard,
      m_dummyClipboardData,
      m_dummyTextClipboard,
      m_dummyImageClipboard,
      m_dummyClipboardOwner,
      m_dummySeq,
      m_dummyFileSeq,
      m_dummyActive,
      m_dummyMeshRelay,
      m_dummyString,
      m_dummyManifest,
      m_dummyPaths,
      m_dummyNames,
      m_dummySentTo,
      m_dummySentSeq,
      m_dummyOwnershipOrigin,
      m_dummyPathResolution,
  };
}

void NullClipboardHost::setPrimaryReceiver(std::unique_ptr<deskflow::fileclip::Receiver>)
{
}

void NullClipboardHost::storeFileSender(BaseClientProxy *, std::unique_ptr<deskflow::fileclip::Sender>)
{
}

} // namespace deskflow::clipboard