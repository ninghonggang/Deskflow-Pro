/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "MeshOutboundIpcServer.h"

#include "base/Log.h"
#include "common/Constants.h"
#include "deskflow/ipc/MeshOutboundIpc.h"

#include <QLocalSocket>

namespace deskflow::core::ipc {

MeshOutboundIpcServer::MeshOutboundIpcServer(QObject *parent)
    : IpcServer(parent, kMeshOutboundIpcName, QStringLiteral("mesh-out"))
{
}

void MeshOutboundIpcServer::processCommand(
    QLocalSocket *clientSocket, const QString &command, const QStringList &parts
)
{
  if (command == QStringLiteral("meshInputSwitchHint")) {
    if (parts.size() >= 2 && !parts.at(1).isEmpty()) {
      writeToClientSocket(clientSocket, QStringLiteral("ok"));
      ipcRequestMeshOutboundInputSwitchHint(parts.at(1));
    } else {
      writeToClientSocket(clientSocket, QStringLiteral("err"));
    }
    return;
  }
  LOG_WARN("mesh-out ipc: unknown command %s", command.toUtf8().constData());
  writeToClientSocket(clientSocket, QStringLiteral("err"));
}

} // namespace deskflow::core::ipc