/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/clipboard/ClipboardOrchestrator.h"

#include "base/Event.h"
#include "base/Log.h"
#include "deskflow/FileClipboard.h"
#include "deskflow/clipboard/ClipboardMarshalling.h"
#include "deskflow/clipboard/ClipboardOrchestratorFileCommon.h"
#include "deskflow/clipboard/ClipboardOwnership.h"
#include "deskflow/clipboard/IFileClipSessionFactory.h"

#include <chrono>
#include <memory>
#include <thread>
#include <utility>

namespace deskflow::clipboard {

using file_orchestrator::clearFileOfferFields;
using file_orchestrator::OrchestratorPrimaryFilePromiseProvider;
using file_orchestrator::pickFilePathsForItem;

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
  auto receiver = fileClipSessionFactory().createReceiver();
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
  auto sender = fileClipSessionFactory().createSender(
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

} // namespace deskflow::clipboard
