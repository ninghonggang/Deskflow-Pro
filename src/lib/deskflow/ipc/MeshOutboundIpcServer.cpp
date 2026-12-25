/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "MeshOutboundIpcServer.h"

#include "base/Log.h"
#include "common/Constants.h"
#include "deskflow/ipc/MeshOutboundIpc.h"
#include "deskflow/ClipboardTypes.h"
#include "deskflow/ipc/MeshOutboundClipboardRelay.h"
#include "deskflow/ipc/MeshOutboundFileRelay.h"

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
  if (command == QStringLiteral("meshRelayEagerClipboard")) {
    if (parts.size() < 2) {
      writeToClientSocket(clientSocket, QStringLiteral("err"));
      return;
    }
    const QStringList fields = parts.at(1).split(QLatin1Char(','));
    if (fields.size() < 3) {
      writeToClientSocket(clientSocket, QStringLiteral("err"));
      return;
    }
    bool okId = false;
    bool okSeq = false;
    const int id = fields.at(0).toInt(&okId);
    const uint32_t seq = fields.at(1).toUInt(&okSeq);
    if (!okId || !okSeq || id < 0 || id >= static_cast<int>(kClipboardEnd)) {
      writeToClientSocket(clientSocket, QStringLiteral("err"));
      return;
    }
    const std::string marshalled = decodeEagerClipboardMarshalledFromIpc(fields.at(2));
    writeToClientSocket(clientSocket, QStringLiteral("ok"));
    ipcRequestMeshOutboundRelayEagerClipboard(static_cast<ClipboardID>(id), seq, marshalled);
    return;
  }
  if (command == QStringLiteral("meshPrimaryPasteFetch")) {
    if (parts.size() < 2) {
      writeToClientSocket(clientSocket, QStringLiteral("err"));
      return;
    }
    const QStringList fields = parts.at(1).split(QLatin1Char(','));
    if (fields.size() < 3) {
      writeToClientSocket(clientSocket, QStringLiteral("err"));
      return;
    }
    bool okId = false;
    bool okSeq = false;
    bool okItem = false;
    const int id = fields.at(0).toInt(&okId);
    const uint32_t seq = fields.at(1).toUInt(&okSeq);
    const int itemIndex = fields.at(2).toInt(&okItem);
    if (!okId || !okSeq || !okItem || id < 0 || id >= static_cast<int>(kClipboardEnd)) {
      writeToClientSocket(clientSocket, QStringLiteral("err"));
      return;
    }
    const auto paths = ipcDispatchMeshOutboundPasteFetch(static_cast<ClipboardID>(id), seq, itemIndex);
    if (paths.empty()) {
      writeToClientSocket(clientSocket, QStringLiteral("paths="));
      return;
    }
    QStringList encoded;
    for (const auto &path : paths) {
      encoded.append(QString::fromStdString(path));
    }
    writeToClientSocket(clientSocket, QStringLiteral("paths=%1").arg(encoded.join(QLatin1Char('\n'))));
    return;
  }
  LOG_WARN("mesh-out ipc: unknown command %s", command.toUtf8().constData());
  writeToClientSocket(clientSocket, QStringLiteral("err"));
}

} // namespace deskflow::core::ipc