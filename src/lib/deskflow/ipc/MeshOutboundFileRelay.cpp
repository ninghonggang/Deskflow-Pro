/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/ipc/MeshOutboundFileRelay.h"

#include "base/Log.h"
#include "common/Constants.h"
#include "common/VersionInfo.h"

#include <QLocalSocket>
#include <QString>

#include <chrono>
#include <mutex>

namespace {

std::function<std::vector<std::string>(ClipboardID, uint32_t, int)> g_pasteFetchHandler;
std::mutex g_handlerMutex;

bool postToPrimaryCoreIpc(const QString &message)
{
  QLocalSocket socket;
  socket.connectToServer(kCoreIpcName);
  if (!socket.waitForConnected(2000)) {
    LOG_WARN("mesh file relay: primary core ipc not reachable");
    return false;
  }
  const QString versionId = QStringLiteral("%1+%2").arg(kVersion, kVersionGitSha);
  socket.write(QStringLiteral("hello=%1\n").arg(versionId).toUtf8());
  if (!socket.waitForReadyRead(2000)) {
    LOG_WARN("mesh file relay: primary core ipc hello timed out");
    return false;
  }
  const QByteArray payload = message.toUtf8() + '\n';
  qint64 written = 0;
  while (written < payload.size()) {
    const qint64 chunk = socket.write(payload.constData() + written, payload.size() - written);
    if (chunk < 0) {
      LOG_WARN("mesh file relay: primary core ipc write failed");
      return false;
    }
    written += chunk;
    if (!socket.waitForBytesWritten(30000)) {
      LOG_WARN("mesh file relay: primary core ipc write timed out");
      return false;
    }
  }
  return true;
}

QString encodeDescriptorForIpc(const std::string &descriptor)
{
  return QString::fromUtf8(
      QByteArray::fromRawData(descriptor.data(), static_cast<int>(descriptor.size())).toBase64()
  );
}

} // namespace

std::string decodeDescriptorFromIpc(const QString &encoded)
{
  const QByteArray raw = QByteArray::fromBase64(encoded.toUtf8());
  return std::string(raw.constData(), static_cast<size_t>(raw.size()));
}

void ipcSetMeshOutboundFilePasteFetchHandler(
    std::function<std::vector<std::string>(ClipboardID id, uint32_t seq, int itemIndex)> handler
)
{
  std::scoped_lock lock(g_handlerMutex);
  g_pasteFetchHandler = std::move(handler);
}

std::vector<std::string> ipcMeshOutboundFilePasteFetch(ClipboardID id, uint32_t seq, int itemIndex)
{
  QLocalSocket socket;
  socket.connectToServer(kMeshOutboundIpcName);
  if (!socket.waitForConnected(1500)) {
    LOG_WARN("mesh file relay: cannot connect to mesh-outbound ipc");
    return {};
  }
  const QString line =
      QStringLiteral("meshPrimaryPasteFetch=%1,%2,%3\n")
          .arg(static_cast<int>(id))
          .arg(seq)
          .arg(itemIndex);
  socket.write(line.toUtf8());
  if (!socket.waitForBytesWritten(1500)) {
    LOG_WARN("mesh file relay: paste fetch ipc write timed out");
    return {};
  }
  const auto deadline = std::chrono::steady_clock::now() + std::chrono::minutes(3);
  while (std::chrono::steady_clock::now() < deadline) {
    if (socket.waitForReadyRead(200)) {
      break;
    }
    if (socket.state() != QLocalSocket::ConnectedState) {
      LOG_WARN("mesh file relay: paste fetch ipc disconnected");
      return {};
    }
  }
  if (socket.bytesAvailable() == 0 && socket.state() == QLocalSocket::ConnectedState) {
    LOG_WARN("mesh file relay: paste fetch ipc timed out");
    return {};
  }
  const QByteArray response = socket.readAll().trimmed();
  if (response.startsWith("err")) {
    LOG_WARN("mesh file relay: paste fetch ipc error");
    return {};
  }
  if (!response.startsWith("paths=")) {
    LOG_WARN("mesh file relay: unexpected ipc response");
    return {};
  }
  const QString payload = QString::fromUtf8(response.mid(6));
  if (payload.isEmpty()) {
    return {};
  }
  std::vector<std::string> paths;
  for (const auto &part : payload.split(QLatin1Char('\n'), Qt::SkipEmptyParts)) {
    paths.push_back(part.toStdString());
  }
  return paths;
}

void ipcNotifyMeshRelayFileOffer(
    ClipboardID id, uint32_t seq, const std::string &ownerScreen, const std::string &descriptor
)
{
  const QString args = QStringLiteral("%1,%2,%3,%4")
                           .arg(static_cast<int>(id))
                           .arg(seq)
                           .arg(QString::fromStdString(ownerScreen), encodeDescriptorForIpc(descriptor));
  postToPrimaryCoreIpc(QStringLiteral("meshRelayFileOffer=%1").arg(args));
}

//! Called from mesh-outbound IPC server thread (outbound core).
std::vector<std::string> ipcDispatchMeshOutboundPasteFetch(ClipboardID id, uint32_t seq, int itemIndex)
{
  std::scoped_lock lock(g_handlerMutex);
  if (!g_pasteFetchHandler) {
    LOG_WARN("mesh file relay: no paste fetch handler registered");
    return {};
  }
  return g_pasteFetchHandler(id, seq, itemIndex);
}