/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "MeshOutboundIpcClient.h"

#include "common/Constants.h"

namespace deskflow::gui::ipc {

MeshOutboundIpcClient::MeshOutboundIpcClient(QObject *parent)
    : IpcClient(parent, kMeshOutboundIpcName, QStringLiteral("mesh-out"))
{
}

void MeshOutboundIpcClient::sendInputSwitchHint(const QString &targetScreen)
{
  if (targetScreen.isEmpty()) {
    return;
  }
  sendMessage(QStringLiteral("meshInputSwitchHint=%1").arg(targetScreen));
}

} // namespace deskflow::gui::ipc