/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/clipboard/IClipboardHost.h"

class Server;

//! `Server` adapter for `deskflow::clipboard::IClipboardHost`.
class ServerClipboardHost final : public deskflow::clipboard::IClipboardHost
{
public:
  explicit ServerClipboardHost(Server &server);

  bool clipboardEnabled() const override;
  size_t maximumClipboardSizeKb() const override;
  BaseClientProxy *primaryClientProxy() override;
  std::string primaryClientName() const override;
  BaseClientProxy *activeClient() override;
  std::string clientName(const BaseClientProxy *client) const override;
  bool clientFileClipboardSupported(const BaseClientProxy *client) const override;
  bool knowsClient(const BaseClientProxy *client) const override;
  BaseClientProxy *findClientByName(const std::string &name) override;
  void markAllClipboardsDirtyExceptPrimary(ClipboardID id) override;
  deskflow::clipboard::ServerClipboardSlot clipboardSlot(ClipboardID id) override;
  uint32_t bumpFileClipboardSeq(ClipboardID id) override;
  void applyEagerLanesFromClipboard(ClipboardID id, const Clipboard &source) override;

  void sendIpc(const QString &tag, const QString &payload) override;
  void notifyClipboardFailed(const QString &peer, const char *direction, const char *reason) override;
  void sendClipboardProgress(const QString &phase, qint64 done, qint64 total, const QString &peer) override;
  void syncClipboardsToActive() override;
  void syncFileOfferLanesToActive() override;
  void resyncPrimaryClipboardAfterGrab(ClipboardID id, uint32_t seqNum) override;
  void propagateClipboardGrabOwnership(BaseClientProxy *grabber, ClipboardID id, uint32_t seqNum) override;
  bool markPrimaryClipboardStaleIfGrabbedWhileInactive(BaseClientProxy *grabber) override;

  bool fileClipPortSupportsPromise() const override;
  deskflow::clipboard::IClipboardEchoPolicy &clipboardEchoPolicy() override;
  const deskflow::clipboard::IClipboardEchoPolicy &clipboardEchoPolicy() const override;
  IEventQueue *eventQueue() override;

  void failPrimaryReceive() override;
  void stopAllFileSenders(const char *failToken) override;
  void stopFileSender(BaseClientProxy *client, const char *failToken) override;
  bool hasActiveFileSender(const BaseClientProxy *client) const override;
  void resetFileOffer(ClipboardID id) override;

  deskflow::fileclip::Receiver *primaryReceiver() override;
  void setPrimaryReceiver(std::unique_ptr<deskflow::fileclip::Receiver> receiver) override;
  void abortAndClearPrimaryReceiver() override;
  ClipboardID primaryReceiveClipboardId() const override;
  uint32_t primaryReceiveSeq() const override;
  void setPrimaryReceiveContext(
      ClipboardID id, uint32_t seq, std::shared_ptr<deskflow::clipboard::ClipboardFileFetchState> state
  ) override;
  std::shared_ptr<deskflow::clipboard::ClipboardFileFetchState> primaryReceiveState() override;
  void clearPrimaryReceiveState() override;
  void startPrimaryReceiveWatchdog() override;
  void stopPrimaryReceiveWatchdog() override;

  void setPrimaryPromiseContext(ClipboardID id, uint32_t seq) override;
  void clearPrimaryPromiseContext(ClipboardID id) override;
  std::pair<ClipboardID, uint32_t> primaryPromiseContext() const override;
  std::mutex &primaryFetchMutex() override;
  std::shared_ptr<deskflow::clipboard::ClipboardFileFetchState> primaryFetchState() override;
  void setPrimaryFetchState(std::shared_ptr<deskflow::clipboard::ClipboardFileFetchState> state) override;
  void postFileFetchEvent(deskflow::clipboard::ClipboardFileFetchEventData *request) override;
  void postFileFetchComplete(deskflow::clipboard::ClipboardFileFetchCompleteData *data) override;
  bool setPrimaryFilePromise(
      const std::vector<std::string> &names, std::shared_ptr<deskflow::clipboard::IFilePromiseProvider> provider
  ) override;
  void clearPrimaryFilePromise() override;

  void storeFileSender(BaseClientProxy *client, std::unique_ptr<deskflow::fileclip::Sender> sender) override;
  void requestFileClipboardFetch(BaseClientProxy *owner, ClipboardID id, uint32_t seq) override;
  std::vector<std::string> fetchMeshOutboundRelayedFilePaths(ClipboardID id, uint32_t seq, int itemIndex) override;
  void sendFileClipboardCancelToOwner(
      BaseClientProxy *owner, ClipboardID id, uint32_t seq, uint8_t reasonByte
  ) override;

  bool primaryGetClipboard(ClipboardID id, Clipboard *out) override;
  bool primaryGetClipboardFilePaths(ClipboardID id, std::vector<std::string> &paths) override;
  bool peerGetClipboard(const BaseClientProxy *peer, ClipboardID id, Clipboard *out) override;
  void markClipboardDirtyExceptSender(const BaseClientProxy *sender, ClipboardID id) override;
  void primaryMirrorClipboard(ClipboardID id, const Clipboard &data) override;
  void peerSetClipboard(BaseClientProxy *peer, ClipboardID id, Clipboard *data) override;
  void peerSendFileClipboardOffer(
      BaseClientProxy *peer, ClipboardID id, uint32_t seq, const std::string &descriptor
  ) override;
  void peerSendFileClipboardCancel(BaseClientProxy *peer, ClipboardID id, uint32_t seq, uint8_t reasonByte) override;
  deskflow::IStream *peerStream(BaseClientProxy *peer) override;

private:
  Server &m_server;
};