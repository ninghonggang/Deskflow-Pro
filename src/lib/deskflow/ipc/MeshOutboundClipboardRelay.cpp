/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/ipc/MeshOutboundClipboardRelay.h"

#include "base/Log.h"
#include "common/Constants.h"
#include "deskflow/clipboard/ClipboardMarshalling.h"
#include "deskflow/ipc/CoreIpc.h"

#include <QLocalSocket>
#include <QString>

#include <mutex>
#include <utility>

namespace {

std::function<void(ClipboardID, uint32_t, const std::string &)> g_eagerClipboardSink;
std::mutex g_sinkMutex;

bool postToMeshOutboundIpc(const QString &message)
{
  QLocalSocket socket;
  socket.connectToServer(kMeshOutboundIpcName);
  if (!socket.waitForConnected(2000)) {
    LOG_WARN("mesh clipboard relay: mesh-outbound ipc not reachable");
    return false;
  }
  const QByteArray payload = message.toUtf8() + '\n';
  qint64 written = 0;
  while (written < payload.size()) {
    const qint64 chunk = socket.write(payload.constData() + written, payload.size() - written);
    if (chunk < 0) {
      LOG_WARN("mesh clipboard relay: ipc write failed");
      return false;
    }
    written += chunk;
    if (!socket.waitForBytesWritten(60000)) {
      LOG_WARN("mesh clipboard relay: ipc write timed out (%lld/%lld bytes)", written, static_cast<long long>(payload.size()));
      return false;
    }
  }
  return true;
}

QString encodeMarshalledForIpc(const std::string &marshalled)
{
  return QString::fromUtf8(
      QByteArray::fromRawData(marshalled.data(), static_cast<int>(marshalled.size())).toBase64()
  );
}

bool shouldRelayPrimaryEagerToMeshPeer(const std::string &marshalled)
{
  if (marshalled.size() <= 4) {
    LOG_DEBUG("mesh clipboard relay: skip (empty marshalled)");
    return false;
  }
  if (!deskflow::clipboard::clipboardMarshalledWithoutFiles(marshalled)) {
    LOG_DEBUG("mesh clipboard relay: skip (file clipboard uses lazy/COFR path)");
    return false;
  }
  if (!ipcMeshOutboundPeerConnectedForArbitration()) {
    LOG_DEBUG("mesh clipboard relay: skip (mesh-outbound not connected on this core)");
    return false;
  }
  return true;
}

} // namespace

std::string decodeEagerClipboardMarshalledFromIpc(const QString &encoded)
{
  const QByteArray raw = QByteArray::fromBase64(encoded.toUtf8());
  return std::string(raw.constData(), static_cast<size_t>(raw.size()));
}

void ipcSetMeshOutboundEagerClipboardSink(
    std::function<void(ClipboardID id, uint32_t seq, const std::string &marshalled)> handler
)
{
  std::scoped_lock lock(g_sinkMutex);
  g_eagerClipboardSink = std::move(handler);
}

void ipcRequestMeshOutboundRelayEagerClipboard(ClipboardID id, uint32_t seq, const std::string &marshalled)
{
  std::scoped_lock lock(g_sinkMutex);
  if (g_eagerClipboardSink) {
    g_eagerClipboardSink(id, seq, marshalled);
  }
}

void meshRelayPrimaryEagerClipboardFromJoiner(ClipboardID id, uint32_t seq, const std::string &marshalled)
{
  if (!shouldRelayPrimaryEagerToMeshPeer(marshalled)) {
    return;
  }
  const QString args =
      QStringLiteral("%1,%2,%3")
          .arg(static_cast<int>(id))
          .arg(seq)
          .arg(encodeMarshalledForIpc(marshalled));
  if (postToMeshOutboundIpc(QStringLiteral("meshRelayEagerClipboard=%1").arg(args))) {
    LOG_INFO(
        "mesh clipboard relay: queued eager clipboard %d seq=%u (%zu bytes) to authority",
        static_cast<int>(id), seq, marshalled.size()
    );
  }
}
