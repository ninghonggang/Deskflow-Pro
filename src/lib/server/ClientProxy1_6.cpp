/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2015 - 2016 Synergy App Ltd
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "server/ClientProxy1_6.h"

#include "base/Log.h"
#include "deskflow/ClipboardChunk.h"
#include "deskflow/FileClipboard.h"
#include "deskflow/IClipboard.h"
#include "deskflow/ProtocolUtil.h"
#include "deskflow/ProtocolTypes.h"
#include "deskflow/clipboard/transport/ClipboardDataSession.h"
#include "deskflow/ipc/CoreIpc.h"
#include "io/IStream.h"
#include "server/Server.h"

//
// ClientProxy1_6
//

ClientProxy1_6::ClientProxy1_6(const std::string &name, deskflow::IStream *stream, Server *server, IEventQueue *events)
    : ClientProxy1_5(name, stream, server, events),
      m_events(events),
      m_clipboardSender(events, getStream(), QString::fromStdString(name))
{
}

void ClientProxy1_6::setClipboard(ClipboardID id, const IClipboard *clipboard)
{
  setClipboardWithWireSeq(id, clipboard, 0);
}

void ClientProxy1_6::setClipboardWithWireSeq(ClipboardID id, const IClipboard *clipboard, uint32_t wireSeq)
{
  // ignore if this clipboard is already clean
  if (m_clipboard[id].m_dirty) {
    // this clipboard is now clean
    m_clipboard[id].m_dirty = false;
    Clipboard::copy(&m_clipboard[id].m_clipboard, clipboard);

    std::string data = m_clipboard[id].m_clipboard.marshall();
    if (data.size() <= 4) {
      LOG_DEBUG("skipping empty clipboard %d to \"%s\"", static_cast<int>(id), getName().c_str());
      return;
    }

    LOG_DEBUG("sending clipboard %d to \"%s\"", static_cast<int>(id), getName().c_str());

    if (clipboardDataChannelEnabled()) {
      uint32_t seq = wireSeq;
      if (seq == 0) {
        seq = m_outboundSeq.next(id);
      } else {
        m_outboundSeq.adopt(id, seq);
      }
      if (!m_changeNotifier.shouldNotify(id, seq)) {
        return;
      }
      m_stagedSend[id] = StagedClipboard{data, seq};
      ProtocolUtil::writef(getStream(), kMsgCClipboardChanged, static_cast<int>(id), static_cast<uint32_t>(seq));
      getStream()->flush();
      return;
    }

    m_clipboardSender.sendClipboard(std::move(data), id, 0);
  }
}

void ClientProxy1_6::finishClipboardTransfers()
{
  if (clipboardDataChannelEnabled()) {
    retryPendingClipboardDataFetch();
    if (deskflow::clipboard::transport::ClipboardDataSession *session =
            m_server->clipboardDataSessionFor(getName());
        session != nullptr) {
      session->finishOutbound();
    }
    return;
  }
  m_clipboardSender.sendRemaining();
}

void ClientProxy1_6::onClipboardPayloadFromDataChannel(ClipboardID id, uint32_t seq, std::string payload)
{
  applyReceivedClipboard(id, seq, payload);
}

void ClientProxy1_6::applyReceivedClipboard(ClipboardID id, uint32_t seq, std::string &payload)
{
  if (!m_inboundSeq.accept(id, seq)) {
    LOG_DEBUG(
        "clipboard data: stale seq id=%d seq=%u from \"%s\"", static_cast<int>(id), seq, getName().c_str()
    );
    return;
  }
  m_server->clipboardEchoPolicy().noteRemoteWrite(id, seq);
  LOG_DEBUG("received clipboard %d from \"%s\", sequence: %u", static_cast<int>(id), getName().c_str(), seq);
  m_clipboard[id].m_clipboard.unmarshall(payload, 0);
  m_clipboard[id].m_sequenceNumber = seq;
  ipcSendToClient(QStringLiteral("clipboardReceived"), QString::fromStdString(getName()));

  auto *info = new ClipboardInfo;
  info->m_id = id;
  info->m_sequenceNumber = seq;
  m_events->addEvent(Event(EventTypes::ClipboardChanged, getEventTarget(), info));
}

bool ClientProxy1_6::discardControlChannelDclp()
{
  ClipboardID id = 0;
  uint32_t seq = 0;
  const auto r = ClipboardChunk::assemble(
      getStream(), m_clipboardDataCached, id, seq, m_clipboardChunkState, m_server->getMaximumClipboardSizeBytes(),
      true
  );
  if (r == TransferState::Finished || r == TransferState::Error) {
    LOG_WARN("discarded unexpected DCLP on control from \"%s\" (data channel negotiated)", getName().c_str());
    m_clipboardDataCached.clear();
    m_clipboardChunkState = {};
    m_clipboardReceiveIsFile = -1;
  }
  return r != TransferState::Error;
}

bool ClientProxy1_6::recvClipboard()
{
  if (clipboardDataChannelEnabled()) {
    return discardControlChannelDclp();
  }

  // parse message
  ClipboardID id;
  uint32_t seq;

  auto r = ClipboardChunk::assemble(
      getStream(), m_clipboardDataCached, id, seq, m_clipboardChunkState, m_server->getMaximumClipboardSizeBytes()
  );

  if (r == TransferState::Started) {
    m_clipboardReceiveIsFile = -1;
  } else if (r == TransferState::InProgress) {
    if (m_clipboardReceiveIsFile < 0) {
      const auto presence = IClipboard::findFormatInPayload(m_clipboardDataCached, IClipboard::Format::FileList);
      if (presence != IClipboard::FormatPresence::Unknown) {
        m_clipboardReceiveIsFile = presence == IClipboard::FormatPresence::Present ? 1 : 0;
        if (m_clipboardReceiveIsFile == 1) {
          size_t size = ClipboardChunk::getExpectedSize(m_clipboardChunkState);
          ipcSendToClient(
              QStringLiteral("clipboardReceiving"), QStringLiteral("%1,%2").arg(size).arg(QString::fromStdString(getName()))
          );
        }
      }
    }
    if (m_clipboardReceiveIsFile == 1) {
      ipcSendClipboardProgress(
          QStringLiteral("receiving"), static_cast<qint64>(m_clipboardDataCached.size()),
          static_cast<qint64>(ClipboardChunk::getExpectedSize(m_clipboardChunkState)),
          QString::fromStdString(getName())
      );
    }
  } else if (r == TransferState::Finished) {
    applyReceivedClipboard(id, seq, m_clipboardDataCached);
    m_clipboardDataCached.clear();
    m_clipboardDataCached.shrink_to_fit();
    m_clipboardChunkState = {};
    m_clipboardReceiveIsFile = -1;
  } else if (r == TransferState::Error) {
    m_clipboardChunkState = {};
    m_clipboardDataCached.clear();
    m_clipboardReceiveIsFile = -1;
    return false;
  }

  return true;
}

bool ClientProxy1_6::recvClipboardChanged()
{
  ClipboardID id = 0;
  uint32_t seq = 0;
  if (!ProtocolUtil::readf(getStream(), kMsgCClipboardChanged + 4, &id, &seq)) {
    return false;
  }
  if (id >= kClipboardEnd) {
    return false;
  }
  if (!m_inboundSeq.accept(id, seq)) {
    LOG_DEBUG(
        "clipboard changed: stale seq id=%d seq=%u from \"%s\"", static_cast<int>(id), seq, getName().c_str()
    );
    return true;
  }
  LOG_DEBUG("clipboard changed notify: id=%d seq=%u from \"%s\"", static_cast<int>(id), seq, getName().c_str());
  // Fetcher will dial dataPort on its client core; we answer CLBF then DCLP when session is linked.
  ProtocolUtil::writef(getStream(), kMsgCClipboardFetch, static_cast<int>(id), static_cast<uint32_t>(seq));
  getStream()->flush();
  return true;
}

void ClientProxy1_6::retryPendingClipboardDataFetch()
{
  for (ClipboardID id = 0; id < kClipboardEnd; ++id) {
    if (!m_pendingDataFetchSeq[id]) {
      continue;
    }
    const uint32_t seq = *m_pendingDataFetchSeq[id];
    if (!m_stagedSend[id] || m_stagedSend[id]->seq != seq) {
      m_pendingDataFetchSeq[id].reset();
      continue;
    }
    auto *session = m_server->clipboardDataSessionFor(getName());
    if (session == nullptr) {
      continue;
    }
    std::string payload = m_stagedSend[id]->marshalled;
    m_stagedSend[id].reset();
    m_pendingDataFetchSeq[id].reset();
    LOG_DEBUG("clipboard fetch: retry pending id=%d seq=%u to \"%s\"", static_cast<int>(id), seq, getName().c_str());
    session->sendClipboardPayload(std::move(payload), id, seq);
  }
}

bool ClientProxy1_6::recvClipboardFetch()
{
  ClipboardID id = 0;
  uint32_t seq = 0;
  if (!ProtocolUtil::readf(getStream(), kMsgCClipboardFetch + 4, &id, &seq)) {
    return false;
  }
  if (id >= kClipboardEnd) {
    return false;
  }
  const auto staged = m_stagedSend[id];
  if (!staged || staged->seq != seq) {
    LOG_DEBUG(
        "clipboard fetch: no staged payload for id=%d seq=%u from \"%s\"", static_cast<int>(id), seq, getName().c_str()
    );
    return true;
  }
  auto *session = m_server->clipboardDataSessionFor(getName());
  if (session == nullptr) {
    m_pendingDataFetchSeq[id] = seq;
    LOG_DEBUG(
        "clipboard fetch: data session not ready for \"%s\", pending id=%d seq=%u", getName().c_str(),
        static_cast<int>(id), seq
    );
    return true;
  }
  std::string payload = staged->marshalled;
  session->enqueueClipboardPayload(id, seq, std::move(payload));
  m_pendingDataFetchSeq[id].reset();
  m_stagedSend[id].reset();
  return true;
}

void ClientProxy1_6::sendFileClipboardOffer(ClipboardID id, uint32_t seq, const std::string &descriptor)
{
  LOG_DEBUG("file offer: sending id=%d seq=%u to \"%s\"", static_cast<int>(id), seq, getName().c_str());
  ProtocolUtil::writef(getStream(), kMsgCOffer, static_cast<int>(id), static_cast<uint32_t>(seq), &descriptor);
}

void ClientProxy1_6::sendFileClipboardFetch(ClipboardID id, uint32_t seq)
{
  LOG_DEBUG("file fetch: requesting id=%d seq=%u from \"%s\"", static_cast<int>(id), seq, getName().c_str());
  deskflow::fileclip::sendFetch(getStream(), id, seq);
}

void ClientProxy1_6::sendFileClipboardChunk(
    ClipboardID id, uint32_t seq, uint32_t entryIndex, uint64_t offset, const std::string &data
)
{
  deskflow::fileclip::sendChunk(getStream(), id, seq, entryIndex, offset, data);
}

void ClientProxy1_6::sendFileClipboardFinish(
    ClipboardID id, uint32_t seq, uint32_t entryIndex, const std::string &digest
)
{
  deskflow::fileclip::sendFinish(getStream(), id, seq, entryIndex, digest);
}

void ClientProxy1_6::sendFileClipboardCancel(ClipboardID id, uint32_t seq, uint8_t reason)
{
  deskflow::fileclip::sendCancel(getStream(), id, seq, static_cast<deskflow::fileclip::CancelReason>(reason));
}

bool ClientProxy1_6::parseMessage(const uint8_t *code)
{
  if (memcmp(code, kMsgCClipboardChanged, 4) == 0) {
    return recvClipboardChanged();
  }
  if (memcmp(code, kMsgCClipboardFetch, 4) == 0) {
    return recvClipboardFetch();
  }
  if (memcmp(code, kMsgCOffer, 4) == 0) {
    return recvFileOffer();
  }
  if (memcmp(code, kMsgCFetch, 4) == 0) {
    return recvFileFetch();
  }
  if (memcmp(code, kMsgFChunk, 4) == 0) {
    return recvFileChunk();
  }
  if (memcmp(code, kMsgFFinish, 4) == 0) {
    return recvFileFinish();
  }
  if (memcmp(code, kMsgFCancel, 4) == 0) {
    return recvFileCancel();
  }
  return ClientProxy1_5::parseMessage(code);
}

bool ClientProxy1_6::recvFileOffer()
{
  ClipboardID id = 0;
  uint32_t seq = 0;
  std::string descriptor;
  if (!ProtocolUtil::readf(getStream(), kMsgCOffer + 4, &id, &seq, &descriptor)) {
    return false;
  }
  if (id >= kClipboardEnd) {
    return false;
  }
  LOG_INFO("file offer: received id=%d seq=%u from \"%s\" (%zu bytes)", static_cast<int>(id), seq, getName().c_str(), descriptor.size());
  m_server->onFileClipboardOffer(this, id, seq, descriptor);
  return true;
}

bool ClientProxy1_6::recvFileFetch()
{
  ClipboardID id = 0;
  uint32_t seq = 0;
  if (!ProtocolUtil::readf(getStream(), kMsgCFetch + 4, &id, &seq)) {
    return false;
  }
  if (id >= kClipboardEnd) {
    return false;
  }
  LOG_INFO("file fetch: received id=%d seq=%u from \"%s\"", static_cast<int>(id), seq, getName().c_str());
  m_server->onFileClipboardFetch(this, id, seq);
  return true;
}

bool ClientProxy1_6::recvFileChunk()
{
  ClipboardID id = 0;
  uint32_t seq = 0;
  uint32_t entryIndex = 0;
  uint32_t hi = 0;
  uint32_t lo = 0;
  std::string data;
  if (!ProtocolUtil::readf(getStream(), kMsgFChunk + 4, &id, &seq, &entryIndex, &hi, &lo, &data)) {
    return false;
  }
  if (id >= kClipboardEnd) {
    return false;
  }
  const uint64_t offset = (static_cast<uint64_t>(hi) << 32) | lo;
  m_server->onFileClipboardChunk(this, id, seq, entryIndex, offset, data);
  return true;
}

bool ClientProxy1_6::recvFileFinish()
{
  ClipboardID id = 0;
  uint32_t seq = 0;
  uint32_t entryIndex = 0;
  std::string digest;
  if (!ProtocolUtil::readf(getStream(), kMsgFFinish + 4, &id, &seq, &entryIndex, &digest)) {
    return false;
  }
  if (id >= kClipboardEnd) {
    return false;
  }
  m_server->onFileClipboardFinish(this, id, seq, entryIndex, digest);
  return true;
}

bool ClientProxy1_6::recvFileCancel()
{
  ClipboardID id = 0;
  uint32_t seq = 0;
  uint32_t reason = 0;
  if (!ProtocolUtil::readf(getStream(), kMsgFCancel + 4, &id, &seq, &reason)) {
    return false;
  }
  if (id >= kClipboardEnd) {
    return false;
  }
  m_server->onFileClipboardCancel(this, id, seq, static_cast<uint8_t>(reason));
  return true;
}