/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/clipboard/ClipboardPrimaryTransfer.h"

#include "base/Event.h"
#include "base/EventTypes.h"
#include "base/IEventQueue.h"
#include "base/Log.h"
#include "deskflow/FileClipboard.h"
#include "deskflow/clipboard/ClipboardOwnership.h"
#include "deskflow/clipboard/IClipboardHost.h"
#include "deskflow/clipboard/ServerClipboardSlotView.h"

#include <QString>
#include <vector>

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
  slot.pathResolution = ClipboardPathResolution::Ready;
}

} // namespace

ClipboardPrimaryTransfer::ClipboardPrimaryTransfer(IClipboardHost &host) : m_host(host)
{
}

ClipboardPrimaryTransfer::~ClipboardPrimaryTransfer() = default;

void ClipboardPrimaryTransfer::shutdown()
{
  stopPrimaryReceiveWatchdog();
  stopAllFileSenders(nullptr);
  abortAndClearPrimaryReceiver();
}

void ClipboardPrimaryTransfer::stopFileSender(BaseClientProxy *client, const char *failToken)
{
  const auto it = m_fileSenders.find(client);
  if (it == m_fileSenders.end()) {
    return;
  }
  auto sender = std::move(it->second);
  m_fileSenders.erase(it);
  if (sender) {
    const bool wasActive = sender->active();
    sender->setDone(nullptr);
    sender->stop();
    if (wasActive && failToken != nullptr) {
      m_host.notifyClipboardFailed(QString::fromStdString(m_host.clientName(client)), "sending", failToken);
    }
  }
}

void ClipboardPrimaryTransfer::stopAllFileSenders(const char *failToken)
{
  std::vector<BaseClientProxy *> clients;
  clients.reserve(m_fileSenders.size());
  for (const auto &[client, sender] : m_fileSenders) {
    Q_UNUSED(sender);
    clients.push_back(client);
  }
  for (BaseClientProxy *client : clients) {
    stopFileSender(client, failToken);
  }
}

void ClipboardPrimaryTransfer::clearFileOfferSlot(ClipboardID id)
{
  if (id >= kClipboardEnd) {
    return;
  }
  ServerClipboardSlot slot = m_host.clipboardSlot(id);
  clearFileOfferFields(slot);
}

void ClipboardPrimaryTransfer::resetFileOffer(ClipboardID id)
{
  clearFileOfferSlot(id);
  if (m_primaryReceiver && m_primaryReceiveId == id) {
    failPrimaryReceive();
  }
  if (m_primaryPromiseId == id) {
    clearPrimaryPromiseContext(id);
  }
}

void ClipboardPrimaryTransfer::startPrimaryReceiveWatchdog()
{
  if (m_receiveWatchdogTimer != nullptr) {
    return;
  }
  m_lastTransferCancelSerial = deskflow::fileclip::transferCancelSerial();
  IEventQueue *events = m_host.eventQueue();
  m_receiveWatchdogTimer = events->newTimer(1.0, nullptr);
  events->addHandler(EventTypes::Timer, m_receiveWatchdogTimer, [this](const Event &) {
    checkPrimaryReceiveTimeout();
  });
}

void ClipboardPrimaryTransfer::stopPrimaryReceiveWatchdog()
{
  if (m_receiveWatchdogTimer == nullptr) {
    return;
  }
  IEventQueue *events = m_host.eventQueue();
  events->removeHandler(EventTypes::Timer, m_receiveWatchdogTimer);
  events->deleteTimer(m_receiveWatchdogTimer);
  m_receiveWatchdogTimer = nullptr;
}

void ClipboardPrimaryTransfer::checkPrimaryReceiveTimeout()
{
  if (!m_primaryReceiver && m_fileSenders.empty()) {
    stopPrimaryReceiveWatchdog();
    return;
  }

  const uint64_t serial = deskflow::fileclip::transferCancelSerial();
  if (serial != m_lastTransferCancelSerial) {
    m_lastTransferCancelSerial = serial;
    LOG_INFO("file clip: cancel requested from the GUI on the primary");
    stopAllFileSenders("cancelled");
    if (m_primaryReceiver) {
      const ClipboardID id = m_primaryReceiveId;
      const uint32_t seq = m_primaryReceiveSeq;
      const std::string owner = id < kClipboardEnd ? m_host.clipboardSlot(id).clipboardOwner : std::string();
      if (BaseClientProxy *peer = m_host.findClientByName(owner)) {
        m_host.sendFileClipboardCancelToOwner(
            peer, id, seq, static_cast<uint8_t>(deskflow::fileclip::CancelReason::User)
        );
      }
      m_host.notifyClipboardFailed(QString::fromStdString(owner), "receiving", "cancelled");
      failPrimaryReceive();
    }
    if (!m_primaryReceiver && m_fileSenders.empty()) {
      stopPrimaryReceiveWatchdog();
    }
    return;
  }

  if (!m_primaryReceiver) {
    return;
  }
  if (!m_primaryReceiver->stalledFor(deskflow::fileclip::kInactivityTimeoutSeconds)) {
    return;
  }
  const ClipboardID id = m_primaryReceiveId;
  const uint32_t seq = m_primaryReceiveSeq;
  const std::string owner = id < kClipboardEnd ? m_host.clipboardSlot(id).clipboardOwner : std::string();
  LOG_WARN(
      "file clip: incoming transfer stalled for %d s id=%d seq=%u from \"%s\"",
      deskflow::fileclip::kInactivityTimeoutSeconds, static_cast<int>(id), seq, owner.c_str()
  );
  if (BaseClientProxy *peer = m_host.findClientByName(owner)) {
    m_host.sendFileClipboardCancelToOwner(
        peer, id, seq, static_cast<uint8_t>(deskflow::fileclip::CancelReason::Timeout)
    );
  }
  m_host.notifyClipboardFailed(QString::fromStdString(owner), "receiving", "timeout");
  failPrimaryReceive();
}

void ClipboardPrimaryTransfer::failPrimaryReceive()
{
  stopPrimaryReceiveWatchdog();
  if (m_primaryReceiver) {
    m_primaryReceiver->abort();
    m_primaryReceiver.reset();
  }
  if (m_primaryReceiveState) {
    if (m_primaryReceiveState->pendingDone) {
      auto done = std::move(m_primaryReceiveState->pendingDone);
      done(false, {});
    }
    m_primaryReceiveState->finished = true;
    m_primaryReceiveState->ok = false;
  }
  m_primaryReceiveState.reset();
}

deskflow::fileclip::Receiver *ClipboardPrimaryTransfer::primaryReceiver()
{
  return m_primaryReceiver.get();
}

void ClipboardPrimaryTransfer::setPrimaryReceiver(std::unique_ptr<deskflow::fileclip::Receiver> receiver)
{
  m_primaryReceiver = std::move(receiver);
}

void ClipboardPrimaryTransfer::abortAndClearPrimaryReceiver()
{
  if (!m_primaryReceiver) {
    return;
  }
  if (m_primaryReceiver->done()) {
    m_primaryReceiver->releaseKeptStaging();
  } else {
    m_primaryReceiver->abort();
  }
  m_primaryReceiver.reset();
}

void ClipboardPrimaryTransfer::setPrimaryReceiveContext(
    ClipboardID id, uint32_t seq, std::shared_ptr<ClipboardFileFetchState> state
)
{
  m_primaryReceiveId = id;
  m_primaryReceiveSeq = seq;
  m_primaryReceiveState = std::move(state);
}

void ClipboardPrimaryTransfer::setPrimaryPromiseContext(ClipboardID id, uint32_t seq)
{
  m_primaryPromiseId = id;
  m_primaryPromiseSeq = seq;
}

void ClipboardPrimaryTransfer::clearPrimaryPromiseContext(ClipboardID id)
{
  if (m_primaryPromiseId != id) {
    return;
  }
  m_primaryPromiseId = 0;
  m_primaryPromiseSeq = 0;
  std::scoped_lock lock(m_primaryFetchMutex);
  m_primaryFetch.reset();
  m_host.clearPrimaryFilePromise();
}

bool ClipboardPrimaryTransfer::hasActiveFileSender(const BaseClientProxy *client) const
{
  return client != nullptr && m_fileSenders.contains(const_cast<BaseClientProxy *>(client));
}

void ClipboardPrimaryTransfer::storeFileSender(BaseClientProxy *client, std::unique_ptr<deskflow::fileclip::Sender> sender)
{
  m_fileSenders[client] = std::move(sender);
}

} // namespace deskflow::clipboard