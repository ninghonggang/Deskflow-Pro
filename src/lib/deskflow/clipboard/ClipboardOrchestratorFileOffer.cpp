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
  m_host.syncFileOfferLanesToActive();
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
  m_host.syncFileOfferLanesToActive();
}

} // namespace deskflow::clipboard
