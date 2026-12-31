/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2015 - 2016 Synergy App Ltd
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/ClipboardChunk.h"
#include "deskflow/ClipboardSender.h"
#include "deskflow/ClipboardTypes.h"
#include "deskflow/clipboard/ClipboardChangeNotifier.h"
#include "deskflow/clipboard/ClipboardSequence.h"
#include "server/ClientProxy1_5.h"

#include <array>
#include <optional>
#include <string>

class Server;
class IEventQueue;

//! Proxy for client implementing protocol version 1.6
class ClientProxy1_6 : public ClientProxy1_5
{
public:
  ClientProxy1_6(const std::string &name, deskflow::IStream *adoptedStream, Server *server, IEventQueue *events);

  void setClipboard(ClipboardID id, const IClipboard *clipboard) override;
  /** Lane sync: use orchestrator seq so CLCH/DCLP match an earlier grab on the data channel. */
  void setClipboardWithWireSeq(ClipboardID id, const IClipboard *clipboard, uint32_t wireSeq);
  bool recvClipboard() override;
  void finishClipboardTransfers() override;
  void sendFileClipboardOffer(ClipboardID id, uint32_t seq, const std::string &descriptor) override;
  void sendFileClipboardFetch(ClipboardID id, uint32_t seq) override;
  void sendFileClipboardChunk(
      ClipboardID id, uint32_t seq, uint32_t entryIndex, uint64_t offset, const std::string &data
  );
  void sendFileClipboardFinish(ClipboardID id, uint32_t seq, uint32_t entryIndex, const std::string &digest);
  void sendFileClipboardCancel(ClipboardID id, uint32_t seq, uint8_t reason) override;

  void onClipboardPayloadFromDataChannel(ClipboardID id, uint32_t seq, std::string payload);
  void retryPendingClipboardDataFetch();

protected:
  bool parseMessage(const uint8_t *code) override;

private:
  struct StagedClipboard
  {
    std::string marshalled;
    uint32_t seq = 0;
  };

  void applyReceivedClipboard(ClipboardID id, uint32_t seq, std::string &payload);
  bool recvClipboardChanged();
  bool recvClipboardFetch();
  bool discardControlChannelDclp();
  bool recvFileOffer();
  bool recvFileFetch();
  bool recvFileChunk();
  bool recvFileFinish();
  bool recvFileCancel();

  IEventQueue *m_events;
  ClipboardSender m_clipboardSender;
  std::string m_clipboardDataCached;
  ClipboardChunkAssemblyState m_clipboardChunkState;
  //! Whether the transfer being received carries files: -1 unknown yet, 0 no, 1 yes
  int m_clipboardReceiveIsFile = -1;
  std::array<std::optional<StagedClipboard>, kClipboardEnd> m_stagedSend;
  std::array<std::optional<uint32_t>, kClipboardEnd> m_pendingDataFetchSeq{};
  deskflow::clipboard::ClipboardSequenceSource m_outboundSeq;
  deskflow::clipboard::ClipboardSequenceValidator m_inboundSeq;
  deskflow::clipboard::ClipboardChangeNotifier m_changeNotifier;
};
