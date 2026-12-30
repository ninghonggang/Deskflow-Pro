/*
 * Deskflow-Pro — core → GUI IPC commands (connection/mesh port, MB-C5)
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "common/Enums.h"

#include <QtGlobal>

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
  virtual void notifyClipboardFailed(const QString &peer, const QString &direction, const QString &reason) = 0;
  virtual void sendClipboardProgress(const QString &phase, qint64 done, qint64 total, const QString &peer) = 0;
  virtual void sendIpcCommand(const QString &tag, const QString &payload = QString()) = 0;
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
  void notifyClipboardFailed(const QString &peer, const QString &direction, const QString &reason) override;
  void sendClipboardProgress(const QString &phase, qint64 done, qint64 total, const QString &peer) override;
  void sendIpcCommand(const QString &tag, const QString &payload = QString()) override;
};

[[nodiscard]] IGuiCoreIpcPort &guiCoreIpcPort();

} // namespace deskflow::ipc