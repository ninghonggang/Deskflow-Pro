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
#include "deskflow/clipboard/ClipboardOwnership.h"

#include "deskflow/clipboard/IFilePromiseProvider.h"

#include <chrono>
#include <memory>
#include <thread>
#include <utility>

namespace deskflow::clipboard {

namespace {

std::vector<std::string> pickFilePathsForItem(const std::vector<std::string> &itemPaths, int itemIndex)
{
  if (itemIndex < 0) {
    return itemPaths;
  }
  if (static_cast<size_t>(itemIndex) < itemPaths.size()) {
    return {itemPaths[static_cast<size_t>(itemIndex)]};
  }
  return {};
}

class OrchestratorPrimaryFilePromiseProvider final : public IFilePromiseProvider
{
public:
  OrchestratorPrimaryFilePromiseProvider(ClipboardOrchestrator &orchestrator, ClipboardID id, uint32_t seq)
      : m_orchestrator(orchestrator), m_id(id), m_seq(seq)
  {
  }

  void fetchAsync(int itemIndex, FetchDone done) override
  {
    m_orchestrator.enqueuePrimaryFileFetch(m_id, m_seq, itemIndex, std::move(done));
  }

private:
  ClipboardOrchestrator &m_orchestrator;
  ClipboardID m_id;
  uint32_t m_seq;
};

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
  slot.pathResolution = ClipboardPathResolution::Ready;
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
  const uint32_t fileSeq = m_host.bumpFileClipboardSeq(id);
  slot.fileSeqNum = fileSeq;

  LOG_INFO(
      "file clip: primary offered %u file(s), %llu byte(s) in %zu item(s), seq=%u", manifest->fileCount(),
      static_cast<unsigned long long>(total), slot.fileOfferItemNames.size(), fileSeq
  );

  slot.ownershipOrigin = ClipboardOwnershipOrigin::LocalUserCopy;
  slot.pathResolution = ClipboardPathResolution::Ready;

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
  const uint32_t seq = slot.fileSeqNum;
  const std::vector<std::string> names = slot.fileOfferItemNames;
  {
    std::scoped_lock lock(m_host.primaryFetchMutex());
    m_host.setPrimaryFetchState(nullptr);
  }
  m_host.setPrimaryPromiseContext(id, seq);

  LOG_INFO(
      "file clip: installing lazy promise on the primary (%zu item(s), seq=%u)", names.size(), seq
  );
  const auto provider = std::make_shared<OrchestratorPrimaryFilePromiseProvider>(*this, id, seq);
  const bool ok = m_host.setPrimaryFilePromise(names, provider);
  if (!ok) {
    LOG_WARN("file clip: this computer cannot carry a lazy clipboard promise");
    return;
  }
  ServerClipboardSlot after = m_host.clipboardSlot(id);
  after.ownershipOrigin = ClipboardOwnershipOrigin::RemoteOfferInstall;
}

void ClipboardOrchestrator::enqueuePrimaryFileFetch(
    ClipboardID id, uint32_t seq, int itemIndex, IFilePromiseProvider::FetchDone done
)
{
  {
    std::scoped_lock lock(m_host.primaryFetchMutex());
    const auto fetch = m_host.primaryFetchState();
    if (fetch && fetch->id == id && fetch->seq == seq && fetch->finished) {
      if (fetch->ok && done) {
        done(true, pickFilePathsForItem(fetch->paths, itemIndex));
      } else if (done) {
        done(false, {});
      }
      return;
    }
  }
  ServerClipboardSlot slot = m_host.clipboardSlot(id);
  if (slot.fileOfferActive && slot.fileSeqNum == seq && !slot.fileOfferPaths.empty()) {
    if (done) {
      done(true, pickFilePathsForItem(slot.fileOfferPaths, itemIndex));
    }
    return;
  }
  auto *request = new ClipboardFileFetchEventData{id, seq, itemIndex, std::move(done)};
  m_host.postFileFetchEvent(request);
}

void ClipboardOrchestrator::handleFileFetchComplete(const Event &event)
{
  const auto *data = static_cast<const ClipboardFileFetchCompleteData *>(event.getData());
  if (data == nullptr || !data->done) {
    return;
  }
  data->done(data->ok, data->paths);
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
      if (slot.fileOfferSentTo != active || slot.fileOfferSentSeq != slot.fileSeqNum) {
        m_host.peerSendFileClipboardOffer(active, id, slot.fileSeqNum, slot.fileOfferDescriptor);
        slot.fileOfferSentTo = active;
        slot.fileOfferSentSeq = slot.fileSeqNum;
        slot.ownershipOrigin = ClipboardOwnershipOrigin::RemoteOfferInstall;
      }
    } else if (m_host.primaryGetClipboard(id, &slot.clipboard)) {
      slot.clipboardData = slot.clipboard.marshall();
      m_host.peerSetClipboard(active, id, &slot.clipboard);
    }
  } else if (active == primary) {
    const auto [promiseId, promiseSeq] = m_host.primaryPromiseContext();
    if (promiseId != id || promiseSeq != slot.fileSeqNum) {
      installPrimaryFilePromise(id);
    }
  } else if (peerSupportsLazyFile(active) && m_host.clientName(active) != slot.clipboardOwner) {
    if (slot.fileOfferSentTo != active || slot.fileOfferSentSeq != slot.fileSeqNum) {
      m_host.peerSendFileClipboardOffer(active, id, slot.fileSeqNum, slot.fileOfferDescriptor);
      slot.fileOfferSentTo = active;
      slot.fileOfferSentSeq = slot.fileSeqNum;
      slot.ownershipOrigin = ClipboardOwnershipOrigin::RemoteOfferInstall;
    }
  }
  return true;
}

void ClipboardOrchestrator::handleFileFetchRequest(const Event &event)
{
  const auto *req = static_cast<const ClipboardFileFetchEventData *>(event.getData());
  if (req == nullptr || !req->done) {
    return;
  }
  auto fail = [done = req->done] { done(false, {}); };

  if (req->id >= kClipboardEnd) {
    fail();
    return;
  }
  ServerClipboardSlot slot = m_host.clipboardSlot(req->id);
  const std::string primaryName = m_host.primaryClientName();
  if (!slot.fileOfferActive || slot.fileSeqNum != req->seq) {
    LOG_WARN(
        "file clip: primary fetch for stale offer id=%d seq=%u", static_cast<int>(req->id), req->seq
    );
    fail();
    return;
  }
  if (!slot.fileOfferPaths.empty()) {
    req->done(true, pickFilePathsForItem(slot.fileOfferPaths, req->itemIndex));
    return;
  }
  if (slot.clipboardOwner == primaryName) {
    LOG_WARN("file clip: primary fetch for primary-owned offer without staged paths id=%d", static_cast<int>(req->id));
    fail();
    return;
  }
  if (slot.fileOfferMeshOutboundRelay) {
    auto *complete = new ClipboardFileFetchCompleteData{req->done, false, {}};
    IClipboardHost &host = m_host;
    const ClipboardID id = req->id;
    const uint32_t seq = req->seq;
    const int itemIndex = req->itemIndex;
    std::thread([id, seq, itemIndex, complete, &host] {
      auto paths = host.fetchMeshOutboundRelayedFilePaths(id, seq, itemIndex);
      complete->paths = std::move(paths);
      complete->ok = !complete->paths.empty();
      if (complete->paths.empty()) {
        LOG_WARN("file clip: mesh-outbound relay paste fetch returned no paths");
      } else {
        LOG_INFO("file clip: received %zu path(s) via mesh-outbound relay", complete->paths.size());
      }
      host.postFileFetchComplete(complete);
    }).detach();
    return;
  }
  auto state = std::make_shared<ClipboardFileFetchState>();
  state->id = req->id;
  state->seq = req->seq;
  state->itemIndex = req->itemIndex;
  state->pendingDone = req->done;
  {
    std::scoped_lock lock(m_host.primaryFetchMutex());
    m_host.setPrimaryFetchState(state);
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
  if (senderWasOwner && seq < slot.fileSeqNum) {
    LOG_DEBUG("file offer: ignored stale id=%d seq=%u (have %u)", static_cast<int>(id), seq, slot.fileSeqNum);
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

  slot.fileSeqNum = seq;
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
  slot.ownershipOrigin = ClipboardOwnershipOrigin::RemoteOfferInstall;
  slot.pathResolution = ClipboardPathResolution::Ready;
  m_host.syncClipboardsToActive();
}

void ClipboardOrchestrator::adoptMeshOutboundRelayedFileOffer(
    const std::string &ownerScreen, ClipboardID id, uint32_t seq, const std::string &descriptor
)
{
  if (!m_host.clipboardEnabled() || m_host.maximumClipboardSizeKb() == 0 || id >= kClipboardEnd) {
    return;
  }
  ServerClipboardSlot existing = m_host.clipboardSlot(id);
  if (existing.fileOfferActive && existing.fileOfferMeshOutboundRelay &&
      existing.fileOfferDescriptor == descriptor) {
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
  const uint32_t fileSeq = m_host.bumpFileClipboardSeq(id);
  slot.fileSeqNum = fileSeq;
  Q_UNUSED(seq);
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
      static_cast<int>(id), fileSeq, manifest->fileCount(), static_cast<unsigned long long>(total)
  );
  m_host.syncClipboardsToActive();
}

void ClipboardOrchestrator::onFileClipboardFetch(BaseClientProxy *client, ClipboardID id, uint32_t seq)
{
  if (id >= kClipboardEnd) {
    return;
  }
  ServerClipboardSlot slot = m_host.clipboardSlot(id);
  const std::string ownerName = m_host.primaryClientName();
  if (!slot.fileOfferActive || slot.fileSeqNum != seq) {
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
      fetch->paths = staged;
      fetch->ok = true;
      fetch->finished = true;
      if (fetch->pendingDone) {
        auto done = std::move(fetch->pendingDone);
        done(true, pickFilePathsForItem(staged, fetch->itemIndex));
      }
      m_host.setPrimaryFetchState(nullptr);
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