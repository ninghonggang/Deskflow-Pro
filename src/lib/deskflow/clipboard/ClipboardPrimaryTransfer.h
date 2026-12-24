/*
 * Deskflow-Pro — primary-side file receive/sender session state (Phase 1.3)
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/ClipboardTypes.h"
#include "deskflow/clipboard/IPrimaryTransferPort.h"

#include <map>
#include <memory>
#include <mutex>
#include <utility>

class BaseClientProxy;
class EventQueueTimer;

namespace deskflow::fileclip {
class Receiver;
class Sender;
} // namespace deskflow::fileclip

namespace deskflow::clipboard {

class IClipboardHost;

//! Owns protocol 1.9 primary file streaming state; watchdog and cancel policy live here.
class ClipboardPrimaryTransfer
{
public:
  explicit ClipboardPrimaryTransfer(IClipboardHost &host);
  ~ClipboardPrimaryTransfer();

  void shutdown();

  void failPrimaryReceive();
  void stopFileSender(BaseClientProxy *client, const char *failToken = nullptr);
  void stopAllFileSenders(const char *failToken);
  void resetFileOffer(ClipboardID id);

  void startPrimaryReceiveWatchdog();
  void stopPrimaryReceiveWatchdog();

  deskflow::fileclip::Receiver *primaryReceiver();
  void setPrimaryReceiver(std::unique_ptr<deskflow::fileclip::Receiver> receiver);
  void abortAndClearPrimaryReceiver();

  ClipboardID primaryReceiveClipboardId() const
  {
    return m_primaryReceiveId;
  }
  uint32_t primaryReceiveSeq() const
  {
    return m_primaryReceiveSeq;
  }
  void setPrimaryReceiveContext(ClipboardID id, uint32_t seq, std::shared_ptr<ClipboardFileFetchState> state);
  std::shared_ptr<ClipboardFileFetchState> primaryReceiveState()
  {
    return m_primaryReceiveState;
  }
  void clearPrimaryReceiveState()
  {
    m_primaryReceiveState.reset();
  }

  void setPrimaryPromiseContext(ClipboardID id, uint32_t seq);
  void clearPrimaryPromiseContext(ClipboardID id);
  std::pair<ClipboardID, uint32_t> primaryPromiseContext() const
  {
    return {m_primaryPromiseId, m_primaryPromiseSeq};
  }

  std::mutex &primaryFetchMutex()
  {
    return m_primaryFetchMutex;
  }
  std::shared_ptr<ClipboardFileFetchState> primaryFetchState()
  {
    return m_primaryFetch;
  }
  void setPrimaryFetchState(std::shared_ptr<ClipboardFileFetchState> state)
  {
    m_primaryFetch = std::move(state);
  }

  bool hasActiveFileSender(const BaseClientProxy *client) const;
  void storeFileSender(BaseClientProxy *client, std::unique_ptr<deskflow::fileclip::Sender> sender);

private:
  void checkPrimaryReceiveTimeout();
  void clearFileOfferSlot(ClipboardID id);

  IClipboardHost &m_host;

  std::unique_ptr<deskflow::fileclip::Receiver> m_primaryReceiver;
  ClipboardID m_primaryReceiveId = 0;
  uint32_t m_primaryReceiveSeq = 0;
  std::shared_ptr<ClipboardFileFetchState> m_primaryReceiveState;
  std::mutex m_primaryFetchMutex;
  std::shared_ptr<ClipboardFileFetchState> m_primaryFetch;
  ClipboardID m_primaryPromiseId = 0;
  uint32_t m_primaryPromiseSeq = 0;
  std::map<BaseClientProxy *, std::unique_ptr<deskflow::fileclip::Sender>> m_fileSenders;
  EventQueueTimer *m_receiveWatchdogTimer = nullptr;
  uint64_t m_lastTransferCancelSerial = 0;
};

} // namespace deskflow::clipboard