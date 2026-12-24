/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/Clipboard.h"
#include "deskflow/ClipboardTypes.h"
#include "deskflow/FileDrag.h"
#include "deskflow/IClipboard.h"
#include "deskflow/platform/IPlatformEventPump.h"

#include "deskflow/clipboard/ClipboardOwnership.h"
#include "deskflow/clipboard/IFilePromiseProvider.h"

#include <QString>

#include <chrono>
#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <utility>
#include <vector>

class BaseClientProxy;
class IEventQueue;
class PrimaryClient;
namespace deskflow {
class IStream;
}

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

//! Mutable view of one server clipboard slot (file-offer fields + eager cache).
struct ServerClipboardSlot {
  Clipboard &clipboard;
  std::string &clipboardData;
  std::string &clipboardOwner;
  uint32_t &clipboardSeqNum;
  bool &fileOfferActive;
  bool &fileOfferMeshOutboundRelay;
  std::string &fileOfferDescriptor;
  deskflow::filedrag::Manifest &fileOfferManifest;
  std::vector<std::string> &fileOfferPaths;
  std::vector<std::string> &fileOfferItemNames;
  BaseClientProxy *&fileOfferSentTo;
  uint32_t &fileOfferSentSeq;
  ClipboardOwnershipOrigin &ownershipOrigin;
  ClipboardPathResolution &pathResolution;
};

//! Server-side clipboard/file-clip callbacks (adapter implements; no Server.h in orchestrator).
class IClipboardHost
{
public:
  virtual ~IClipboardHost() = default;

  virtual bool clipboardEnabled() const = 0;
  virtual size_t maximumClipboardSizeKb() const = 0;
  virtual BaseClientProxy *primaryClientProxy() = 0;
  virtual std::string primaryClientName() const = 0;
  virtual BaseClientProxy *activeClient() = 0;
  virtual std::string clientName(const BaseClientProxy *client) const = 0;
  virtual bool clientFileClipboardSupported(const BaseClientProxy *client) const = 0;
  virtual bool knowsClient(const BaseClientProxy *client) const = 0;
  virtual BaseClientProxy *findClientByName(const std::string &name) = 0;
  virtual void markAllClipboardsDirtyExceptPrimary(ClipboardID id) = 0;
  virtual ServerClipboardSlot clipboardSlot(ClipboardID id) = 0;

  virtual void sendIpc(const QString &tag, const QString &payload = QString()) = 0;
  virtual void notifyClipboardFailed(const QString &peer, const char *direction, const char *reason) = 0;
  virtual void sendClipboardProgress(const QString &phase, qint64 done, qint64 total, const QString &peer) = 0;
  virtual void scheduleSyncWhenMouseIdle() = 0;

  virtual void resyncPrimaryClipboardAfterGrab(ClipboardID id, uint32_t seqNum) = 0;
  virtual void propagateClipboardGrabOwnership(BaseClientProxy *grabber, ClipboardID id) = 0;
  //! Returns true when primary grab happened while a remote screen was active (stale flag set).
  virtual bool markPrimaryClipboardStaleIfGrabbedWhileInactive(BaseClientProxy *grabber) = 0;

  virtual bool fileClipPortSupportsPromise() const = 0;
  virtual deskflow::platform::IPlatformEventPump *platformEventPump() = 0;
  virtual IEventQueue *eventQueue() = 0;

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
  virtual void postFileFetchEvent(ClipboardFileFetchEventData *request) = 0;
  virtual void postFileFetchComplete(ClipboardFileFetchCompleteData *data) = 0;
  virtual bool setPrimaryFilePromise(
      const std::vector<std::string> &names, std::shared_ptr<IFilePromiseProvider> provider
  ) = 0;

  virtual void storeFileSender(BaseClientProxy *client, std::unique_ptr<deskflow::fileclip::Sender> sender) = 0;
  virtual void requestFileClipboardFetch(BaseClientProxy *owner, ClipboardID id, uint32_t seq) = 0;
  virtual std::vector<std::string> fetchMeshOutboundRelayedFilePaths(ClipboardID id, uint32_t seq, int itemIndex) = 0;
  virtual void sendFileClipboardCancelToOwner(
      BaseClientProxy *owner, ClipboardID id, uint32_t seq, uint8_t reasonByte
  ) = 0;

  virtual bool primaryGetClipboard(ClipboardID id, Clipboard *out) = 0;
  virtual bool primaryGetClipboardFilePaths(ClipboardID id, std::vector<std::string> &paths) = 0;
  virtual bool peerGetClipboard(const BaseClientProxy *peer, ClipboardID id, Clipboard *out) = 0;
  virtual void markClipboardDirtyExceptSender(const BaseClientProxy *sender, ClipboardID id) = 0;
  virtual void primaryMirrorClipboard(ClipboardID id, const Clipboard &data) = 0;
  virtual void peerSetClipboard(BaseClientProxy *peer, ClipboardID id, Clipboard *data) = 0;
  virtual void peerSendFileClipboardOffer(
      BaseClientProxy *peer, ClipboardID id, uint32_t seq, const std::string &descriptor
  ) = 0;
  virtual void peerSendFileClipboardCancel(BaseClientProxy *peer, ClipboardID id, uint32_t seq, uint8_t reasonByte) = 0;
  virtual deskflow::IStream *peerStream(BaseClientProxy *peer) = 0;
};

} // namespace deskflow::clipboard