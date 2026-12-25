/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/ipc/MeshOutboundClipboardRelay.h"

#include "base/Log.h"
#include "common/Constants.h"
#include "common/Settings.h"
#include "deskflow/MeshRuntimeAccess.h"
#include "deskflow/clipboard/ClipboardMarshalling.h"
#include "deskflow/ipc/CoreIpc.h"
#include "deskflow/mesh/MeshLayoutAuthority.h"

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
  socket.write(message.toUtf8() + "\n");
  socket.waitForBytesWritten(2000);
  return true;
}

QString encodeMarshalledForIpc(const std::string &marshalled)
{
  return QString::fromUtf8(
      QByteArray::fromRawData(marshalled.data(), static_cast<int>(marshalled.size())).toBase64()
  );
}

bool shouldRelayFromJoinerPrimary(const std::string &marshalled)
{
  if (marshalled.size() <= 4) {
    return false;
  }
  if (!deskflow::clipboard::clipboardMarshalledWithoutFiles(marshalled)) {
    return false;
  }
  if (!deskflow::mesh::MeshRuntimeAccess::isMeshGroupConfigured()) {
    return false;
  }
  const auto plan = deskflow::mesh::MeshRuntimeAccess::currentPlan();
  const QString localName = Settings::value(Settings::Core::ComputerName).toString();
  const QString localStableId = deskflow::mesh::localMeshHostStableId();
  if (deskflow::mesh::isLocalLayoutAuthority(plan, localName, localStableId)) {
    return false;
  }
  return ipcMeshOutboundPeerConnectedForArbitration();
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
  if (!shouldRelayFromJoinerPrimary(marshalled)) {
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
