/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/clipboard/IFileTransferUI.h"

#include "deskflow/ipc/IGuiCoreIpcPort.h"

namespace deskflow::clipboard {

void IpcFileTransferUI::reportProgress(
    const QString &phase, const qint64 done, const qint64 total, const QString &peer
)
{
  deskflow::ipc::guiCoreIpcPort().sendClipboardProgress(phase, done, total, peer);
}

void IpcFileTransferUI::reportFailed(const QString &peer, const QString &direction, const QString &reason)
{
  deskflow::ipc::guiCoreIpcPort().notifyClipboardFailed(peer, direction, reason);
}

IFileTransferUI &fileTransferUI()
{
  static IpcFileTransferUI ui;
  return ui;
}

} // namespace deskflow::clipboard