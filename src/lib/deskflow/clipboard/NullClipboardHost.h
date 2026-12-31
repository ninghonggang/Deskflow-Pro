/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/clipboard/IClipboardHost.h"
#include "deskflow/clipboard/TimeWindowEchoPolicy.h"

#include <chrono>
#include <climits>

namespace deskflow::clipboard {

//! No-op host for unit tests that only exercise registry / lazy-flag sync.
class NullClipboardHost : public IClipboardHost
{
public:
  bool clipboardEnabled() const override { return true; }
  size_t maximumClipboardSizeKb() const override { return SIZE_MAX; }
  BaseClientProxy *primaryClientProxy() override { return nullptr; }
  std::string primaryClientName() const override { return {}; }
  BaseClientProxy *activeClient() override { return nullptr; }
  std::string clientName(const BaseClientProxy *) const override { return {}; }
  bool clientFileClipboardSupported(const BaseClientProxy *) const override { return false; }
  bool knowsClient(const BaseClientProxy *) const override { return false; }
  BaseClientProxy *findClientByName(const std::string &) override { return nullptr; }
  void markAllClipboardsDirtyExceptPrimary(ClipboardID) override {}
  uint32_t bumpFileClipboardSeq(ClipboardID) override
  {
    return 0;
  }
  void applyEagerLanesFromClipboard(ClipboardID, const Clipboard &) override {}

  ServerClipboardSlot clipboardSlot(ClipboardID id) override;

  void sendIpc(const QString &, const QString &) override {}
  void notifyClipboardFailed(const QString &, const char *, const char *) override {}
  void sendClipboardProgress(const QString &, qint64, qint64, const QString &) override {}
  void syncClipboardsToActive() override {}
  void syncFileOfferLanesToActive() override {}
  void resyncPrimaryClipboardAfterGrab(ClipboardID, uint32_t) override {}
  void propagateClipboardGrabOwnership(BaseClientProxy *, ClipboardID, uint32_t) override {}
  bool markPrimaryClipboardStaleIfGrabbedWhileInactive(BaseClientProxy *) override { return false; }

  bool fileClipPortSupportsPromise() const override { return false; }
  IClipboardEchoPolicy &clipboardEchoPolicy() override { return m_echoPolicy; }
  const IClipboardEchoPolicy &clipboardEchoPolicy() const override { return m_echoPolicy; }
  IEventQueue *eventQueue() override { return nullptr; }

  void failPrimaryReceive() override {}
  void stopAllFileSenders(const char *) override {}
  void stopFileSender(BaseClientProxy *, const char *) override {}
  bool hasActiveFileSender(const BaseClientProxy *) const override { return false; }
  void resetFileOffer(ClipboardID) override {}

  deskflow::fileclip::Receiver *primaryReceiver() override { return nullptr; }
  void setPrimaryReceiver(std::unique_ptr<deskflow::fileclip::Receiver> receiver) override;
  void abortAndClearPrimaryReceiver() override {}
  ClipboardID primaryReceiveClipboardId() const override { return 0; }
  uint32_t primaryReceiveSeq() const override { return 0; }
  void setPrimaryReceiveContext(ClipboardID, uint32_t, std::shared_ptr<ClipboardFileFetchState>) override {}
  std::shared_ptr<ClipboardFileFetchState> primaryReceiveState() override { return nullptr; }
  void clearPrimaryReceiveState() override {}
  void startPrimaryReceiveWatchdog() override {}
  void stopPrimaryReceiveWatchdog() override {}

  void setPrimaryPromiseContext(ClipboardID, uint32_t) override {}
  void clearPrimaryPromiseContext(ClipboardID) override {}
  std::pair<ClipboardID, uint32_t> primaryPromiseContext() const override { return {0, 0}; }
  std::mutex &primaryFetchMutex() override { return m_mutex; }
  std::shared_ptr<ClipboardFileFetchState> primaryFetchState() override { return nullptr; }
  void setPrimaryFetchState(std::shared_ptr<ClipboardFileFetchState>) override {}
  void postFileFetchEvent(ClipboardFileFetchEventData *) override {}
  void postFileFetchComplete(ClipboardFileFetchCompleteData *) override {}
  bool setPrimaryFilePromise(const std::vector<std::string> &, std::shared_ptr<IFilePromiseProvider>) override
  {
    return false;
  }
  void clearPrimaryFilePromise() override {}

  void storeFileSender(BaseClientProxy *, std::unique_ptr<deskflow::fileclip::Sender> sender) override;
  void requestFileClipboardFetch(BaseClientProxy *, ClipboardID, uint32_t) override {}
  std::vector<std::string> fetchMeshOutboundRelayedFilePaths(ClipboardID, uint32_t, int) override { return {}; }
  void sendFileClipboardCancelToOwner(BaseClientProxy *, ClipboardID, uint32_t, uint8_t) override {}

  bool primaryGetClipboard(ClipboardID, Clipboard *) override { return false; }
  bool primaryGetClipboardFilePaths(ClipboardID, std::vector<std::string> &) override { return false; }
  bool peerGetClipboard(const BaseClientProxy *, ClipboardID, Clipboard *) override { return false; }
  void markClipboardDirtyExceptSender(const BaseClientProxy *, ClipboardID) override {}
  void primaryMirrorClipboard(ClipboardID, const Clipboard &) override {}
  void peerSetClipboard(BaseClientProxy *, ClipboardID, Clipboard *) override {}
  void peerSendFileClipboardOffer(BaseClientProxy *, ClipboardID, uint32_t, const std::string &) override {}
  void peerSendFileClipboardCancel(BaseClientProxy *, ClipboardID, uint32_t, uint8_t) override {}
  deskflow::IStream *peerStream(BaseClientProxy *) override { return nullptr; }

private:
  Clipboard m_dummyClipboard;
  Clipboard m_dummyTextClipboard;
  Clipboard m_dummyImageClipboard;
  std::string m_dummyClipboardData;
  std::string m_dummyClipboardOwner;
  std::string m_dummyString;
  uint32_t m_dummySeq = 0;
  uint32_t m_dummyFileSeq = 0;
  bool m_dummyActive = false;
  bool m_dummyMeshRelay = false;
  deskflow::filedrag::Manifest m_dummyManifest;
  std::vector<std::string> m_dummyPaths;
  std::vector<std::string> m_dummyNames;
  BaseClientProxy *m_dummySentTo = nullptr;
  uint32_t m_dummySentSeq = 0;
  ClipboardOwnershipOrigin m_dummyOwnershipOrigin = ClipboardOwnershipOrigin::Unknown;
  ClipboardPathResolution m_dummyPathResolution = ClipboardPathResolution::Ready;
  std::mutex m_mutex;
  TimeWindowEchoPolicy m_echoPolicy;
};

} // namespace deskflow::clipboard