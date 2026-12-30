/*
 * Deskflow-Pro — core → GUI IPC commands (connection/mesh port, MB-C5)
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "common/Enums.h"

#include <QString>
#include <QStringList>

namespace deskflow::ipc {

class IGuiCoreIpcPort
{
public:
  virtual ~IGuiCoreIpcPort() = default;

  virtual void sendMeshPeerEndpoint(const QString &peerScreen, const QString &host, quint16 servicePort) = 0;
  virtual void sendConnectionState(deskflow::core::ConnectionState state) = 0;
  virtual void sendConnectedClients(const QStringList &clientNames) = 0;
  virtual void sendUnrecognisedClient(const QString &clientName) = 0;
  virtual void sendMeshRelayInputSwitchHint(const QString &targetScreen) = 0;
  virtual void sendMeshPanicDisconnect() = 0;
};

class BarrierGuiCoreIpcPort final : public IGuiCoreIpcPort
{
public:
  void sendMeshPeerEndpoint(const QString &peerScreen, const QString &host, quint16 servicePort) override;
  void sendConnectionState(deskflow::core::ConnectionState state) override;
  void sendConnectedClients(const QStringList &clientNames) override;
  void sendUnrecognisedClient(const QString &clientName) override;
  void sendMeshRelayInputSwitchHint(const QString &targetScreen) override;
  void sendMeshPanicDisconnect() override;
};

[[nodiscard]] IGuiCoreIpcPort &guiCoreIpcPort();

} // namespace deskflow::ipc