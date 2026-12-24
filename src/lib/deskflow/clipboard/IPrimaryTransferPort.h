/*
 * Deskflow-Pro — primary file receive / outbound senders (Phase 1.3)
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/ClipboardTypes.h"
#include "deskflow/clipboard/IFilePromiseProvider.h"

#include <chrono>
#include <cstdint>
#include <functional>
#include <memory>
#include <mutex>
#include <utility>
#include <vector>

class BaseClientProxy;
class IEventQueue;

namespace deskflow::fileclip {
class Receiver;
class Sender;
} // namespace deskflow::fileclip

namespace deskflow::clipboard {

struct ClipboardFileFetchState {
  ClipboardID id = 0;
  uint32_t seq = 0;
  int itemIndex = -1;
  bool finished = false;
  bool ok = false;
  std::vector<std::string> paths;
  IFilePromiseProvider::FetchDone pendingDone;
  std::chrono::steady_clock::time_point lastActivity{std::chrono::steady_clock::now()};
};

struct ClipboardFileFetchEventData {
  ClipboardID id = 0;
  uint32_t seq = 0;
  int itemIndex = -1;
  IFilePromiseProvider::FetchDone done;
};

struct ClipboardFileFetchCompleteData {
  IFilePromiseProvider::FetchDone done;
  bool ok = false;
  std::vector<std::string> paths;
};

//! Primary-side file streaming session (receive + per-peer senders).
class IPrimaryTransferPort
{
public:
  virtual ~IPrimaryTransferPort() = default;

  virtual IEventQueue *eventQueue() = 0;
  virtual void postFileFetchEvent(ClipboardFileFetchEventData *request) = 0;
  virtual void postFileFetchComplete(ClipboardFileFetchCompleteData *data) = 0;

  virtual void failPrimaryReceive() = 0;
  virtual void stopAllFileSenders(const char *failToken) = 0;
  virtual void stopFileSender(BaseClientProxy *client, const char *failToken = nullptr) = 0;
  virtual bool hasActiveFileSender(const BaseClientProxy *client) const = 0;
  virtual void resetFileOffer(ClipboardID id) = 0;

  virtual deskflow::fileclip::Receiver *primaryReceiver() = 0;
  virtual void setPrimaryReceiver(std::unique_ptr<deskflow::fileclip::Receiver> receiver) = 0;
  virtual void abortAndClearPrimaryReceiver() = 0;
  virtual ClipboardID primaryReceiveClipboardId() const = 0;
  virtual uint32_t primaryReceiveSeq() const = 0;
  virtual void setPrimaryReceiveContext(ClipboardID id, uint32_t seq, std::shared_ptr<ClipboardFileFetchState> state) = 0;
  virtual std::shared_ptr<ClipboardFileFetchState> primaryReceiveState() = 0;
  virtual void clearPrimaryReceiveState() = 0;
  virtual void startPrimaryReceiveWatchdog() = 0;
  virtual void stopPrimaryReceiveWatchdog() = 0;

  virtual void setPrimaryPromiseContext(ClipboardID id, uint32_t seq) = 0;
  virtual void clearPrimaryPromiseContext(ClipboardID id) = 0;
  virtual std::pair<ClipboardID, uint32_t> primaryPromiseContext() const = 0;
  virtual std::mutex &primaryFetchMutex() = 0;
  virtual std::shared_ptr<ClipboardFileFetchState> primaryFetchState() = 0;
  virtual void setPrimaryFetchState(std::shared_ptr<ClipboardFileFetchState> state) = 0;
  virtual void storeFileSender(BaseClientProxy *client, std::unique_ptr<deskflow::fileclip::Sender> sender) = 0;
};

} // namespace deskflow::clipboard