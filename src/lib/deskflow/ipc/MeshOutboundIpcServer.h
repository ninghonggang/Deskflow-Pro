/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/ipc/IpcServer.h"

class QLocalSocket;

namespace deskflow::core::ipc {

class MeshOutboundIpcServer final : public IpcServer
{
  Q_OBJECT

public:
  explicit MeshOutboundIpcServer(QObject *parent);

  void processCommand(QLocalSocket *clientSocket, const QString &command, const QStringList &parts) override;
};

} // namespace deskflow::core::ipc