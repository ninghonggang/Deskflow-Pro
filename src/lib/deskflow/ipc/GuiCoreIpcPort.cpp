/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/ipc/IGuiCoreIpcPort.h"

#include "deskflow/ipc/CoreIpc.h"

namespace deskflow::ipc {

void BarrierGuiCoreIpcPort::sendMeshPeerEndpoint(
    const QString &peerScreen, const QString &host, const quint16 servicePort
)
{
  ipcSendToClient(
      QStringLiteral("meshPeerEndpoint"),
      QStringLiteral("%1,%2,%3").arg(peerScreen, host, QString::number(servicePort))
  );
}

void BarrierGuiCoreIpcPort::sendConnectionState(const deskflow::core::ConnectionState state)
{
  ipcSendConnectionState(state);
}

void BarrierGuiCoreIpcPort::sendConnectedClients(const QStringList &clientNames)
{
  ipcSendToClient(QStringLiteral("connectedClients"), clientNames.join(QLatin1Char(',')));
}

void BarrierGuiCoreIpcPort::sendUnrecognisedClient(const QString &clientName)
{
  ipcSendToClient(QStringLiteral("unrecognisedClient"), clientName);
}

void BarrierGuiCoreIpcPort::sendMeshRelayInputSwitchHint(const QString &targetScreen)
{
  ipcSendToClient(QStringLiteral("meshRelayInputSwitchHint"), targetScreen);
}

void BarrierGuiCoreIpcPort::sendMeshPanicDisconnect()
{
  ipcSendToClient(QStringLiteral("meshPanic"), QStringLiteral("disconnect"));
}

void BarrierGuiCoreIpcPort::notifyClipboardFailed(
    const QString &peer, const QString &direction, const QString &reason
)
{
  ipcSendToClient(QStringLiteral("clipboardFailed"), QStringLiteral("%1,%2,%3").arg(peer, direction, reason));
}

void BarrierGuiCoreIpcPort::sendClipboardProgress(
    const QString &phase, const qint64 done, const qint64 total, const QString &peer
)
{
  ipcSendClipboardProgress(phase, done, total, peer);
}

void BarrierGuiCoreIpcPort::sendIpcCommand(const QString &tag, const QString &payload)
{
  ipcSendToClient(tag, payload);
}

IGuiCoreIpcPort &guiCoreIpcPort()
{
  static BarrierGuiCoreIpcPort kPort;
  return kPort;
}

} // namespace deskflow::ipc