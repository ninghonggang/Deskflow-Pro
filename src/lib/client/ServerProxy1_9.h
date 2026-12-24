/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Synergy App Ltd
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "client/ServerProxy1_8.h"
#include "deskflow/FileClipboard.h"
#include "deskflow/clipboard/IFilePromiseProvider.h"

#include <cstdint>
#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

class ServerProxy1_9PasteBroker;

//! Proxy for server implementing protocol version 1.9 (paste-time file clipboard)
/*!
The server relays metadata-only file offers (COFR): either our own files (when
the server asks for them with CFET, we stream FCHK/FFIN from the paths captured
at copy time) or files owned by another computer (we install a lazy promise on
this computer's clipboard; a paste sends CFET and stages the incoming files).
*/
class ServerProxy1_9 : public ServerProxy1_8
{
public:
  ServerProxy1_9(Client *client, deskflow::IStream *stream, IEventQueue *events);
  ~ServerProxy1_9() override;

  bool onFileOffer(ClipboardID id, uint32_t seq, const std::string &descriptor) override;

protected:
  ConnectionResult parseMessage(const uint8_t *code) override;

private:
  struct PendingPasteFetch {
    int itemIndex = -1;
    deskflow::clipboard::IFilePromiseProvider::FetchDone done;
  };

  bool recvFileOfferFromServer();
  bool recvFileFetch();
  bool recvFileChunk();
  bool recvFileFinish();
  bool recvFileCancel();

  void stopSender();
  void resetReceive();
  void requestPasteFetch(int itemIndex, deskflow::clipboard::IFilePromiseProvider::FetchDone done);
  void flushPendingPasteFetches(bool ok);
  void cancelPendingPasteFetches();
  [[nodiscard]] std::vector<std::string> stagedPathsForItem(int itemIndex) const;
  bool ensureReceiveStarted(ClipboardID id, uint32_t seq);
  void armReceiveInactivityTimer(ClipboardID id, uint32_t seq);
  void disarmReceiveInactivityTimer();
  void failReceive(ClipboardID id, uint32_t seq, deskflow::fileclip::CancelReason reason, const char *ipcToken);

  friend class ServerProxy1_9PasteBroker;

public:
  //! Paste-time fetch for mesh-outbound relay IPC (primary server core).
  std::vector<std::string> meshPasteFetch(ClipboardID id, uint32_t seq, int itemIndex);

  //! Incoming transfer from the server to this computer (paste on this side).
  struct ReceiveState
  {
    mutable std::mutex mutex;
    std::unique_ptr<deskflow::fileclip::Receiver> receiver;
    ClipboardID id = 0;
    uint32_t seq = 0;
    bool started = false;
    bool done = false;
    bool failed = false;
    //! fileclip cancel counter when this receive started (GUI Cancel bumps it).
    uint64_t cancelSerial = 0;
    std::vector<std::string> staged;
  };
  ReceiveState m_receive;

  //! Offer the server sent us (files owned by another computer).
  bool m_hasOffer = false;
  ClipboardID m_offerId = 0;
  uint32_t m_offerSeq = 0;
  std::string m_offerDescriptor;

  std::vector<PendingPasteFetch> m_pendingPasteFetches;
  std::shared_ptr<ServerProxy1_9PasteBroker> m_pasteBroker;
  EventQueueTimer *m_receiveInactivityTimer = nullptr;

  //! Outgoing transfer of our own offered files (server asked with CFET).
  std::unique_ptr<deskflow::fileclip::Sender> m_sender;
  ClipboardID m_senderId = 0;
  uint32_t m_senderSeq = 0;
  bool m_senderAnnounced = false;
};