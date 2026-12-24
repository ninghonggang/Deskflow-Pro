/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2025-2026 Synergy App Ltd
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "CoreIpcServer.h"

#include "deskflow/ipc/CoreIpc.h"
#include "deskflow/ipc/MeshOutboundFileRelay.h"

#include "base/Log.h"
#include "deskflow/ClipboardTypes.h"
#include "common/Constants.h"
#include "deskflow/FileClipboard.h"

#include <QLocalSocket>

namespace deskflow::core::ipc {

static CoreIpcServer *s_instance = nullptr;

CoreIpcServer::CoreIpcServer(QObject *parent) : IpcServer(parent, kCoreIpcName, QStringLiteral("core"))
{
  assert(s_instance == nullptr);
  s_instance = this;
}

CoreIpcServer &CoreIpcServer::instance()
{
  assert(s_instance != nullptr);
  return *s_instance;
}

void CoreIpcServer::processCommand(QLocalSocket *clientSocket, const QString &command, const QStringList &parts)
{
  Q_UNUSED(parts)
  if (command == QStringLiteral("stop")) {
    LOG_DEBUG("core ipc server got stop message");
    writeToClientSocket(clientSocket, QStringLiteral("ok"));
    broadcastCommand(QStringLiteral("bye"));
    Q_EMIT stopProcessRequested();
    return;
  }
  if (command == QStringLiteral("clipboardCancel")) {
    LOG_DEBUG("core ipc server got clipboard cancel request");
    writeToClientSocket(clientSocket, QStringLiteral("ok"));
    deskflow::fileclip::requestTransferCancel();
    return;
  }
  if (command == QStringLiteral("meshRelayFileOffer")) {
    if (parts.size() < 2) {
      writeToClientSocket(clientSocket, QStringLiteral("err"));
      return;
    }
  const QStringList fields = parts.at(1).split(QLatin1Char(','));
    if (fields.size() < 4) {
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
    const std::string owner = fields.at(2).toStdString();
    const std::string descriptor = decodeDescriptorFromIpc(fields.at(3));
    writeToClientSocket(clientSocket, QStringLiteral("ok"));
    ipcDispatchMeshRelayFileOffer(static_cast<ClipboardID>(id), seq, owner, descriptor);
    return;
  }
  if (command == QStringLiteral("meshOutboundPeer")) {
    const bool connected = parts.size() >= 2 && parts.at(1) == QLatin1String("1");
    LOG_INFO("core ipc: mesh outbound peer %s", connected ? "connected" : "disconnected");
    writeToClientSocket(clientSocket, QStringLiteral("ok"));
    ipcNotifyMeshOutboundPeerConnected(connected);
    return;
  }
  LOG_WARN("core ipc server got unknown command: %s", command.toUtf8().constData());
}

} // namespace deskflow::core::ipc
