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

#include <chrono>
#include <memory>
#include <thread>
#include <utility>

namespace deskflow::clipboard {

using file_orchestrator::clearFileOfferFields;
using file_orchestrator::OrchestratorPrimaryFilePromiseProvider;
using file_orchestrator::pickFilePathsForItem;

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
