/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/clipboard/ClipboardOrchestrator.h"

#include "base/Event.h"
#include "base/IEventQueue.h"
#include "base/Log.h"
#include "deskflow/FileClipboard.h"
#include "deskflow/clipboard/ClipboardMarshalling.h"

#include <chrono>
#include <future>
#include <thread>
#include <utility>

namespace deskflow::clipboard {

namespace {

void clearFileOfferFields(ServerClipboardSlot &slot)
{
  slot.fileOfferActive = false;
  slot.fileOfferMeshOutboundRelay = false;
  slot.fileOfferDescriptor.clear();
  slot.fileOfferManifest = {};
  slot.fileOfferPaths.clear();
  slot.fileOfferItemNames.clear();
  slot.fileOfferSentTo = nullptr;
  slot.fileOfferSentSeq = 0;
  slot.fileOfferSentAtSet = false;
}

} // namespace

bool ClipboardOrchestrator::peerSupportsLazyFile(const BaseClientProxy *client) const
{
  if (client == nullptr || !m_host.clientFileClipboardSupported(client)) {
    return false;
  }
  return peerSupportsLazyFile(m_host.clientName(client));
}

bool ClipboardOrchestrator::tryHandlePrimaryFileOffer(ClipboardID id, uint32_t seqNum, const std::vector<std::string> &paths)
{
  const auto manifest = deskflow::fileclip::manifestFromPaths(paths);
  if (!manifest || manifest->entries.empty()) {
    return false;
  }
  ServerClipboardSlot slot = m_host.clipboardSlot(id);
  const uint64_t total = manifest->totalSize();
  const uint64_t limit = static_cast<uint64_t>(m_host.maximumClipboardSizeKb()) * 1024;
  if (total > limit) {
    LOG_WARN(
        "file clip: not offering %llu bytes, limit is %llu bytes", static_cast<unsigned long long>(total),
        static_cast<unsigned long long>(limit)
    );
    m_host.sendIpc(
        QStringLiteral("clipboardOverLimit"),
        QStringLiteral("%1,%2").arg(static_cast<qint64>(total)).arg(static_cast<qint64>(limit))
    );
    m_host.sendIpc(QStringLiteral("clipboardPreparingCancelled"));
    clearFileOfferFields(slot);
    slot.clipboardData = slot.clipboard.marshall();
    return true;
  }

  slot.fileOfferActive = true;
  slot.fileOfferSentTo = nullptr;
  slot.fileOfferSentSeq = 0;
  if (m_host.primaryReceiver() != nullptr) {
    m_host.notifyClipboardFailed(QString::fromStdString(slot.clipboardOwner), "receiving", "superseded");
    m_host.failPrimaryReceive();
  }
  m_host.stopAllFileSenders("superseded");
  slot.fileOfferDescriptor = deskflow::fileclip::encodeDescriptor(*manifest);
  slot.fileOfferManifest = *manifest;
  slot.fileOfferPaths = paths;
  slot.fileOfferItemNames = topLevelItemNames(*manifest);
  slot.clipboardData = slot.fileOfferDescriptor;
  slot.clipboardSeqNum = seqNum;

  LOG_INFO(
      "file clip: primary offered %u file(s), %llu byte(s) in %zu item(s), seq=%u", manifest->fileCount(),
      static_cast<unsigned long long>(total), slot.fileOfferItemNames.size(), seqNum
  );

  m_host.markAllClipboardsDirtyExceptPrimary(id);

  BaseClientProxy *active = m_host.activeClient();
  BaseClientProxy *primary = m_host.primaryClientProxy();
  if (active != primary && !peerSupportsLazyFile(active)) {
    if (m_host.primaryGetClipboard(id, &slot.clipboard)) {
      slot.clipboardData = slot.clipboard.marshall();
      m_host.peerSetClipboard(active, id, &slot.clipboard);
    }
  }
  return true;
}

void ClipboardOrchestrator::installPrimaryFilePromise(ClipboardID id)
{
  if (!m_host.fileClipPortSupportsPromise()) {
    LOG_WARN("file clip: primary file port does not support lazy promises; skipping install");
    return;
  }

  ServerClipboardSlot slot = m_host.clipboardSlot(id);
  const uint32_t seq = slot.clipboardSeqNum;
  const std::vector<std::string> names = slot.fileOfferItemNames;
  {
    std::scoped_lock lock(m_host.primaryFetchMutex());
    m_host.setPrimaryFetchState(nullptr);
  }
  m_host.setPrimaryPromiseContext(id, seq);

  LOG_INFO(
      "file clip: installing lazy promise on the primary (%zu item(s), seq=%u)", names.size(), seq
  );
  const bool ok = m_host.setPrimaryFilePromise(names, [this, id, seq](int itemIndex) -> std::vector<std::string> {
    auto pick = [itemIndex](const std::vector<std::string> &itemPaths) -> std::vector<std::string> {
      if (itemIndex < 0) {
        return itemPaths;
      }
      if (static_cast<size_t>(itemIndex) < itemPaths.size()) {
        return {itemPaths[static_cast<size_t>(itemIndex)]};
      }
      return {};
    };

    {
      std::scoped_lock lock(m_host.primaryFetchMutex());
      const auto fetch = m_host.primaryFetchState();
      if (fetch && fetch->id == id && fetch->seq == seq && fetch->finished && fetch->ok) {
        return pick(fetch->paths);
      }
    }

    auto state = std::make_shared<ClipboardFileFetchState>();
    state->id = id;
    state->seq = seq;
    {
      std::scoped_lock lock(m_host.primaryFetchMutex());
      m_host.setPrimaryFetchState(state);
    }
    auto *request = new ClipboardFileFetchEventData{id, seq, itemIndex, state};
    m_host.postFileFetchEvent(request);

    std::unique_lock lock(state->mutex);
    while (!state->finished) {
      if (state->cv.wait_for(lock, std::chrono::milliseconds(20), [&] { return state->finished; })) {
        break;
      }
      const auto idle = std::chrono::steady_clock::now() - state->lastActivity;
      if (idle >= std::chrono::seconds(deskflow::fileclip::kInactivityTimeoutSeconds)) {
        break;
      }
      lock.unlock();
      if (auto *pump = m_host.platformEventPump(); pump != nullptr) {
        pump->pumpOnce(20);
      }
      lock.lock();
    }
    if (!state->finished || !state->ok) {
      LOG_WARN("file clip: paste fetch failed or timed out (id=%d seq=%u)", static_cast<int>(id), seq);
      return {};
    }
    return pick(state->paths);
  });
  if (!ok) {
    LOG_WARN("file clip: this computer cannot carry a lazy clipboard promise");
  }
}

bool ClipboardOrchestrator::syncClipboardFileOffer(ClipboardID id)
{
  ServerClipboardSlot slot = m_host.clipboardSlot(id);
  if (slot.fileOfferActive && slot.clipboardData != slot.fileOfferDescriptor &&
      clipboardMarshalledWithoutFiles(slot.clipboardData)) {
    clearFileOfferFields(slot);
  }
  if (slot.fileOfferActive && slot.fileOfferDescriptor.empty()) {
    LOG_DEBUG("file clip: clearing invalid file offer on clipboard %d (missing descriptor)", static_cast<int>(id));
    clearFileOfferFields(slot);
    return false;
  }
  const std::string primaryName = m_host.primaryClientName();
  if (slot.fileOfferActive && slot.clipboardOwner == primaryName && slot.fileOfferPaths.empty()) {
    LOG_DEBUG(
        "file clip: clearing invalid primary file offer on clipboard %d (missing paths)", static_cast<int>(id)
    );
    clearFileOfferFields(slot);
    return false;
  }
  if (!slot.fileOfferActive) {
    return false;
  }

  const bool ownerIsPrimary = slot.clipboardOwner == primaryName;
  BaseClientProxy *active = m_host.activeClient();
  BaseClientProxy *primary = m_host.primaryClientProxy();

  if (ownerIsPrimary) {
    if (active == primary) {
      return true;
    }
    if (peerSupportsLazyFile(active)) {
      if (slot.fileOfferSentTo != active || slot.fileOfferSentSeq != slot.clipboardSeqNum) {
        m_host.peerSendFileClipboardOffer(active, id, slot.clipboardSeqNum, slot.fileOfferDescriptor);
        slot.fileOfferSentTo = active;
        slot.fileOfferSentSeq = slot.clipboardSeqNum;
        slot.fileOfferSentAt = std::chrono::steady_clock::now();
        slot.fileOfferSentAtSet = true;
      }
    } else if (m_host.primaryGetClipboard(id, &slot.clipboard)) {
      slot.clipboardData = slot.clipboard.marshall();
      m_host.peerSetClipboard(active, id, &slot.clipboard);
    }
  } else if (active == primary) {
    const auto [promiseId, promiseSeq] = m_host.primaryPromiseContext();
    if (promiseId != id || promiseSeq != slot.clipboardSeqNum) {
      installPrimaryFilePromise(id);
    }
  } else if (peerSupportsLazyFile(active) && m_host.clientName(active) != slot.clipboardOwner) {
    if (slot.fileOfferSentTo != active || slot.fileOfferSentSeq != slot.clipboardSeqNum) {
      m_host.peerSendFileClipboardOffer(active, id, slot.clipboardSeqNum, slot.fileOfferDescriptor);
      slot.fileOfferSentTo = active;
      slot.fileOfferSentSeq = slot.clipboardSeqNum;
      slot.fileOfferSentAt = std::chrono::steady_clock::now();
      slot.fileOfferSentAtSet = true;
    }
  }
  return true;
}

void ClipboardOrchestrator::handleFileFetchRequest(const Event &event)
{
  const auto *req = static_cast<const ClipboardFileFetchEventData *>(event.getData());
  if (req == nullptr || !req->state) {
    return;
  }
  auto state = req->state;
  auto fail = [state] {
    std::scoped_lock lock(state->mutex);
    state->finished = true;
    state->ok = false;
    state->cv.notify_all();
  };

  if (req->id >= kClipboardEnd) {
    fail();
    return;
  }
  ServerClipboardSlot slot = m_host.clipboardSlot(req->id);
  const std::string primaryName = m_host.primaryClientName();
  if (!slot.fileOfferActive || slot.clipboardOwner == primaryName || slot.clipboardSeqNum != req->seq) {
    LOG_WARN(
        "file clip: primary fetch for stale offer id=%d seq=%u", static_cast<int>(req->id), req->seq
    );
    fail();
    return;
  }
  if (slot.fileOfferMeshOutboundRelay) {
    auto pathsFuture = std::async(std::launch::async, [this, req] {
      return m_host.fetchMeshOutboundRelayedFilePaths(req->id, req->seq, req->itemIndex);
    });
    std::vector<std::string> paths;
    for (;;) {
      if (pathsFuture.wait_for(std::chrono::milliseconds(0)) == std::future_status::ready) {
        paths = pathsFuture.get();
        break;
      }
      if (auto *pump = m_host.platformEventPump(); pump != nullptr) {
        pump->pumpOnce(20);
      } else {
        std::this_thread::sleep_for(std::chrono::milliseconds(20));
      }
    }
    {
      std::scoped_lock lock(state->mutex);
      state->paths = paths;
      state->finished = true;
      state->ok = !paths.empty();
      state->cv.notify_all();
    }
    if (paths.empty()) {
      LOG_WARN("file clip: mesh-outbound relay paste fetch returned no paths");
    } else {
      LOG_INFO("file clip: received %zu path(s) via mesh-outbound relay", paths.size());
    }
    return;
  }
  BaseClientProxy *owner = m_host.findClientByName(slot.clipboardOwner);
  if (owner == nullptr || owner == m_host.primaryClientProxy()) {
    fail();
    return;
  }

  if (m_host.primaryReceiver() != nullptr) {
    m_host.notifyClipboardFailed(QString::fromStdString(slot.clipboardOwner), "receiving", "superseded");
    m_host.failPrimaryReceive();
  }
  auto receiver = std::make_unique<deskflow::fileclip::Receiver>();
  if (!receiver->start(req->id, req->seq, slot.fileOfferManifest)) {
    LOG_WARN("file clip: cannot stage incoming files id=%d seq=%u", static_cast<int>(req->id), req->seq);
    m_host.notifyClipboardFailed(QString::fromStdString(slot.clipboardOwner), "receiving", "failed");
    fail();
    return;
  }
  m_host.setPrimaryReceiver(std::move(receiver));
  m_host.setPrimaryReceiveContext(req->id, req->seq, state);
  LOG_INFO(
      "file clip: primary pasted, fetching id=%d seq=%u from \"%s\" (%u file(s), %llu bytes)", static_cast<int>(req->id),
      req->seq, slot.clipboardOwner.c_str(), slot.fileOfferManifest.fileCount(),
      static_cast<unsigned long long>(m_host.primaryReceiver()->total())
  );
  const auto total = static_cast<qint64>(m_host.primaryReceiver()->total());
  m_host.sendIpc(
      QStringLiteral("clipboardReceiving"),
      QStringLiteral("%1,%2").arg(total).arg(QString::fromStdString(slot.clipboardOwner))
  );
  m_host.startPrimaryReceiveWatchdog();
  m_host.requestFileClipboardFetch(owner, req->id, req->seq);
}

void ClipboardOrchestrator::onFileClipboardOffer(
    BaseClientProxy *sender, ClipboardID id, uint32_t seq, const std::string &descriptor
)
{
  if (!m_host.clipboardEnabled() || m_host.maximumClipboardSizeKb() == 0 || id >= kClipboardEnd) {
    return;
  }
  if (!m_host.knowsClient(sender)) {
    return;
  }
  ServerClipboardSlot slot = m_host.clipboardSlot(id);
  const std::string senderName = m_host.clientName(sender);
  const bool senderWasOwner = slot.clipboardOwner == senderName;
  if (senderWasOwner && seq < slot.clipboardSeqNum) {
    LOG_DEBUG("file offer: ignored stale id=%d seq=%u (have %u)", static_cast<int>(id), seq, slot.clipboardSeqNum);
    return;
  }
  if (!senderWasOwner) {
    const std::string primaryName = m_host.primaryClientName();
    if (slot.clipboardOwner != primaryName) {
      LOG_DEBUG(
          "file offer: ignored id=%d seq=%u from \"%s\" (clipboard owned by \"%s\")", static_cast<int>(id), seq,
          senderName.c_str(), slot.clipboardOwner.c_str()
      );
      return;
    }
    LOG_DEBUG(
        "file offer: adopting owner \"%s\" for id=%d seq=%u (was \"%s\")", senderName.c_str(), static_cast<int>(id), seq,
        slot.clipboardOwner.c_str()
    );
    slot.clipboardOwner = senderName;
  }
  const auto manifest = deskflow::fileclip::decodeDescriptor(descriptor);
  if (!manifest || manifest->entries.empty()) {
    LOG_WARN(
        "file offer: invalid descriptor from \"%s\" id=%d seq=%u", m_host.clientName(sender).c_str(),
        static_cast<int>(id), seq
    );
    return;
  }
  const uint64_t total = manifest->totalSize();
  const uint64_t limit = static_cast<uint64_t>(m_host.maximumClipboardSizeKb()) * 1024;
  if (total > limit) {
    LOG_WARN(
        "file offer: refused id=%d seq=%u from \"%s\" (%llu > %llu bytes)", static_cast<int>(id), seq,
        m_host.clientName(sender).c_str(), static_cast<unsigned long long>(total), static_cast<unsigned long long>(limit)
    );
    m_host.sendIpc(
        QStringLiteral("clipboardOverLimit"),
        QStringLiteral("%1,%2").arg(static_cast<qint64>(total)).arg(static_cast<qint64>(limit))
    );
    return;
  }

  slot.clipboardSeqNum = seq;
  slot.fileOfferSentTo = nullptr;
  slot.fileOfferSentSeq = 0;
  slot.fileOfferActive = true;
  slot.fileOfferDescriptor = descriptor;
  slot.fileOfferManifest = *manifest;
  slot.fileOfferPaths.clear();
  slot.fileOfferItemNames = topLevelItemNames(*manifest);
  slot.clipboardData = descriptor;

  LOG_INFO(
      "file offer: \"%s\" offered %u file(s), %llu byte(s) in %zu item(s), seq=%u", m_host.clientName(sender).c_str(),
      manifest->fileCount(), static_cast<unsigned long long>(total), slot.fileOfferItemNames.size(), seq
  );
  m_host.scheduleSyncWhenMouseIdle();
}

void ClipboardOrchestrator::adoptMeshOutboundRelayedFileOffer(
    const std::string &ownerScreen, ClipboardID id, uint32_t seq, const std::string &descriptor
)
{
  if (!m_host.clipboardEnabled() || m_host.maximumClipboardSizeKb() == 0 || id >= kClipboardEnd) {
    return;
  }
  ServerClipboardSlot existing = m_host.clipboardSlot(id);
  if (existing.fileOfferActive && existing.fileOfferMeshOutboundRelay && existing.clipboardSeqNum == seq) {
    return;
  }
  const auto manifest = deskflow::fileclip::decodeDescriptor(descriptor);
  if (!manifest || manifest->entries.empty()) {
    LOG_WARN("file offer: invalid mesh-relay descriptor id=%d seq=%u", static_cast<int>(id), seq);
    return;
  }
  const uint64_t total = manifest->totalSize();
  const uint64_t limit = static_cast<uint64_t>(m_host.maximumClipboardSizeKb()) * 1024;
  if (total > limit) {
    LOG_WARN(
        "file offer: refused mesh-relay id=%d seq=%u (%llu > %llu bytes)", static_cast<int>(id), seq,
        static_cast<unsigned long long>(total), static_cast<unsigned long long>(limit)
    );
    return;
  }

  ServerClipboardSlot slot = m_host.clipboardSlot(id);
  const std::string owner = ownerScreen.empty() ? std::string("mesh-peer") : ownerScreen;

  slot.clipboardOwner = owner;
  slot.clipboardSeqNum = seq;
  slot.fileOfferActive = true;
  slot.fileOfferMeshOutboundRelay = true;
  slot.fileOfferDescriptor = descriptor;
  slot.fileOfferManifest = *manifest;
  slot.fileOfferPaths.clear();
  slot.fileOfferItemNames = topLevelItemNames(*manifest);
  slot.clipboardData = descriptor;
  slot.fileOfferSentTo = nullptr;
  slot.fileOfferSentSeq = 0;

  LOG_INFO(
      "file offer: mesh-outbound relay adopted \"%s\" id=%d seq=%u (%u file(s), %llu bytes)", owner.c_str(),
      static_cast<int>(id), seq, manifest->fileCount(), static_cast<unsigned long long>(total)
  );
  m_host.scheduleSyncWhenMouseIdle();
}

void ClipboardOrchestrator::onFileClipboardFetch(BaseClientProxy *client, ClipboardID id, uint32_t seq)
{
  if (id >= kClipboardEnd) {
    return;
  }
  ServerClipboardSlot slot = m_host.clipboardSlot(id);
  const std::string ownerName = m_host.primaryClientName();
  if (!slot.fileOfferActive || slot.clipboardSeqNum != seq) {
    LOG_WARN(
        "file fetch: \"%s\" asked for stale offer id=%d seq=%u", m_host.clientName(client).c_str(), static_cast<int>(id),
        seq
    );
    m_host.peerSendFileClipboardCancel(client, id, seq, static_cast<uint8_t>(deskflow::fileclip::CancelReason::Superseded));
    return;
  }
  if (slot.clipboardOwner != ownerName) {
    LOG_WARN(
        "file fetch: \"%s\" asked for files owned by \"%s\" id=%d seq=%u (unsupported)", m_host.clientName(client).c_str(),
        slot.clipboardOwner.c_str(), static_cast<int>(id), seq
    );
    m_host.peerSendFileClipboardCancel(client, id, seq, static_cast<uint8_t>(deskflow::fileclip::CancelReason::SourceFailed));
    return;
  }

  m_host.stopFileSender(client);
  auto sender = std::make_unique<deskflow::fileclip::Sender>(
      m_host.eventQueue(), m_host.peerStream(client), id, seq, slot.fileOfferPaths
  );
  auto *raw = sender.get();
  auto announced = std::make_shared<bool>(false);
  const QString peer = QString::fromStdString(m_host.clientName(client));
  sender->setProgress([this, peer, raw, announced](uint64_t sent, uint64_t total) {
    if (!*announced) {
      *announced = true;
      m_host.sendIpc(
          QStringLiteral("clipboardSending"),
          QStringLiteral("%1,%2").arg(QString::number(total), peer)
      );
    }
    m_host.sendClipboardProgress(QStringLiteral("sending"), static_cast<qint64>(sent), static_cast<qint64>(total), peer);
  });
  sender->setDone([this, peer](bool ok, deskflow::fileclip::CancelReason reason) {
    if (ok) {
      m_host.sendIpc(QStringLiteral("clipboardSent"), peer);
      return;
    }
    LOG_WARN(
        "file clip: streaming files to \"%s\" failed (%s)", peer.toStdString().c_str(),
        deskflow::fileclip::cancelReasonToken(reason)
    );
    m_host.notifyClipboardFailed(peer, "sending", deskflow::fileclip::cancelReasonToken(reason));
  });
  if (!sender->start()) {
    LOG_WARN("file clip: cannot start streaming files to \"%s\"", m_host.clientName(client).c_str());
    m_host.peerSendFileClipboardCancel(client, id, seq, static_cast<uint8_t>(deskflow::fileclip::CancelReason::SourceFailed));
    m_host.notifyClipboardFailed(peer, "sending", "source_unavailable");
    return;
  }
  m_host.storeFileSender(client, std::move(sender));
  m_host.startPrimaryReceiveWatchdog();
  LOG_INFO(
      "file clip: streaming id=%d seq=%u to \"%s\" (%llu bytes)", static_cast<int>(id), seq,
      m_host.clientName(client).c_str(), static_cast<unsigned long long>(raw->total())
  );
}

void ClipboardOrchestrator::onFileClipboardChunk(
    BaseClientProxy *client, ClipboardID id, uint32_t seq, uint32_t entryIndex, uint64_t offset, const std::string &data
)
{
  deskflow::fileclip::Receiver *receiver = m_host.primaryReceiver();
  if (receiver == nullptr || m_host.primaryReceiveClipboardId() != id || m_host.primaryReceiveSeq() != seq) {
    LOG_DEBUG("file clip: unexpected chunk from \"%s\" id=%d seq=%u", m_host.clientName(client).c_str(), static_cast<int>(id), seq);
    return;
  }
  if (!receiver->onChunk(entryIndex, offset, data)) {
    LOG_WARN("file clip: bad chunk from \"%s\" id=%d seq=%u", m_host.clientName(client).c_str(), static_cast<int>(id), seq);
    m_host.peerSendFileClipboardCancel(client, id, seq, static_cast<uint8_t>(deskflow::fileclip::CancelReason::VerifyFailed));
    m_host.notifyClipboardFailed(
        QString::fromStdString(m_host.clipboardSlot(id).clipboardOwner), "receiving", "verify_failed"
    );
    m_host.failPrimaryReceive();
    return;
  }
  if (auto state = m_host.primaryReceiveState()) {
    std::scoped_lock lock(state->mutex);
    state->lastActivity = std::chrono::steady_clock::now();
  }
  const ServerClipboardSlot slot = m_host.clipboardSlot(id);
  m_host.sendClipboardProgress(
      QStringLiteral("receiving"), static_cast<qint64>(receiver->received()), static_cast<qint64>(receiver->total()),
      QString::fromStdString(slot.clipboardOwner)
  );
}

void ClipboardOrchestrator::onFileClipboardFinish(
    BaseClientProxy *client, ClipboardID id, uint32_t seq, uint32_t entryIndex, const std::string &digest
)
{
  deskflow::fileclip::Receiver *receiver = m_host.primaryReceiver();
  if (receiver == nullptr || m_host.primaryReceiveClipboardId() != id || m_host.primaryReceiveSeq() != seq) {
    return;
  }
  if (!receiver->onFinish(entryIndex, digest)) {
    LOG_WARN(
        "file clip: verification failed from \"%s\" id=%d seq=%u", m_host.clientName(client).c_str(),
        static_cast<int>(id), seq
    );
    m_host.peerSendFileClipboardCancel(client, id, seq, static_cast<uint8_t>(deskflow::fileclip::CancelReason::VerifyFailed));
    m_host.notifyClipboardFailed(
        QString::fromStdString(m_host.clipboardSlot(id).clipboardOwner), "receiving", "verify_failed"
    );
    m_host.failPrimaryReceive();
    return;
  }
  if (!receiver->done()) {
    return;
  }
  const std::vector<std::string> staged = receiver->stagedPaths();
  const QString peer = QString::fromStdString(m_host.clipboardSlot(id).clipboardOwner);
  LOG_INFO(
      "file clip: received %zu item(s) from \"%s\" id=%d seq=%u", staged.size(), peer.toStdString().c_str(),
      static_cast<int>(id), seq
  );
  m_host.stopPrimaryReceiveWatchdog();
  m_host.abortAndClearPrimaryReceiver();
  m_host.clearPrimaryReceiveState();

  ServerClipboardSlot slot = m_host.clipboardSlot(id);
  clearFileOfferFields(slot);

  {
    std::scoped_lock lock(m_host.primaryFetchMutex());
    const auto fetch = m_host.primaryFetchState();
    if (fetch && fetch->id == id && fetch->seq == seq) {
      std::scoped_lock stateLock(fetch->mutex);
      fetch->paths = staged;
      fetch->ok = true;
      fetch->finished = true;
      fetch->cv.notify_all();
    }
  }
  m_host.sendIpc(QStringLiteral("clipboardReceived"), peer);
}

void ClipboardOrchestrator::onFileClipboardCancel(
    BaseClientProxy *client, ClipboardID id, uint32_t seq, uint8_t reasonByte
)
{
  const auto reason = static_cast<deskflow::fileclip::CancelReason>(reasonByte);
  const char *token = deskflow::fileclip::cancelReasonToken(reason);
  LOG_WARN(
      "file clip: cancel from \"%s\" id=%d seq=%u reason=%s", m_host.clientName(client).c_str(), static_cast<int>(id),
      seq, token
  );
  if (m_host.primaryReceiver() != nullptr && m_host.primaryReceiveClipboardId() == id && m_host.primaryReceiveSeq() == seq) {
    m_host.notifyClipboardFailed(QString::fromStdString(m_host.clipboardSlot(id).clipboardOwner), "receiving", token);
    m_host.failPrimaryReceive();
  }
  m_host.stopFileSender(client, token);
}

} // namespace deskflow::clipboard