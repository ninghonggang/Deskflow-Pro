/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Synergy App Ltd
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "CoreIpc.h"

#include "CoreIpcServer.h"
#include "base/Log.h"

#include <QElapsedTimer>
#include <QMetaEnum>
#include <QMutex>
#include <QMutexLocker>

#include <algorithm>
#include <atomic>

namespace {

std::atomic<bool> g_meshOutboundPeerConnected{false};
MeshRelayFileOfferHandler g_meshRelayFileOfferHandler;
QMutex g_meshRelayHandlerMutex;

struct ProgressThrottle
{
  QMutex mutex;
  QElapsedTimer timer;
};

ProgressThrottle &progressThrottle()
{
  static ProgressThrottle throttle;
  return throttle;
}

} // namespace

bool ipcMeshOutboundPeerConnectedForArbitration()
{
  return g_meshOutboundPeerConnected.load(std::memory_order_acquire);
}

void ipcNotifyMeshOutboundPeerConnected(bool connected)
{
  const bool previous = g_meshOutboundPeerConnected.exchange(connected, std::memory_order_acq_rel);
  if (previous != connected) {
    LOG_INFO("mesh outbound peer %s (D-01 input arbitration)", connected ? "connected" : "disconnected");
  }
}

void ipcSendToClient(const QString &command, const QString &args)
{
  // Queued because callers may not be on the main thread,
  // and QLocalSocket can only be written to from its owning thread.
  auto &server = deskflow::core::ipc::CoreIpcServer::instance();
  QMetaObject::invokeMethod(
      &server, [command, args] { deskflow::core::ipc::CoreIpcServer::instance().broadcastCommand(command, args); },
      Qt::QueuedConnection
  );
}

void ipcSendConnectionState(deskflow::core::ConnectionState state)
{
  const auto metaEnum = QMetaEnum::fromType<deskflow::core::ConnectionState>();
  ipcSendToClient(QStringLiteral("connectionState"), metaEnum.valueToKey(static_cast<int>(state)));
}

void ipcSendClipboardProgress(const QString &direction, qint64 sent, qint64 total, const QString &peer)
{
  // Only large transfers need a visible progress window; do not bother the GUI
  // for ordinary text/image clipboard updates.
  static constexpr qint64 kMinimumProgressBytes = 1024 * 1024;
  // A transfer reports one chunk every 64 KiB, which is far more often than a
  // progress bar can show. Ten updates per second is enough.
  static constexpr qint64 kProgressIntervalMs = 100;
  if (total < kMinimumProgressBytes || sent < 0) {
    return;
  }

  const auto clamped = std::min(sent, total);

  auto &throttle = progressThrottle();
  QMutexLocker lock(&throttle.mutex);
  const bool force = clamped >= total || !throttle.timer.isValid();
  if (!force && throttle.timer.elapsed() < kProgressIntervalMs) {
    return;
  }
  throttle.timer.restart();
  lock.unlock();

  ipcSendToClient(
      QStringLiteral("clipboardProgress"),
      QStringLiteral("%1,%2,%3,%4").arg(direction).arg(clamped).arg(total).arg(peer)
  );
}

void ipcSendMeshAuthorityLayout(quint64 revision, const QString &layoutJson)
{
  ipcSendToClient(
      QStringLiteral("meshAuthorityLayout"), QStringLiteral("%1|%2").arg(revision).arg(layoutJson)
  );
}

void ipcSetMeshRelayFileOfferHandler(MeshRelayFileOfferHandler handler)
{
  QMutexLocker lock(&g_meshRelayHandlerMutex);
  g_meshRelayFileOfferHandler = std::move(handler);
}

void ipcDispatchMeshRelayFileOffer(ClipboardID id, uint32_t seq, const std::string &ownerScreen, const std::string &descriptor)
{
  QMutexLocker lock(&g_meshRelayHandlerMutex);
  if (g_meshRelayFileOfferHandler) {
    g_meshRelayFileOfferHandler(id, seq, ownerScreen, descriptor);
  } else {
    LOG_WARN("mesh file relay: no primary server handler for relayed file offer");
  }
}