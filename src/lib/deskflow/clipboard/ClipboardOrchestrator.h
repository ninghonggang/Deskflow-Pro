/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/clipboard/CapabilityFlags.h"
#include "deskflow/clipboard/CapabilityRegistry.h"
#include "deskflow/clipboard/ClipboardPrimaryTransfer.h"
#include "deskflow/clipboard/IClipboardHost.h"
#include "deskflow/clipboard/IFilePromiseProvider.h"

#include <string>
#include <vector>

class BaseClientProxy;
class Event;

namespace deskflow::clipboard {

//! Application-layer clipboard file coordination (server-side policy).
class ClipboardOrchestrator
{
public:
  ClipboardOrchestrator(CapabilityRegistry &registry, IClipboardHost &host);

  CapabilityRegistry &registry()
  {
    return m_registry;
  }

  const CapabilityRegistry &registry() const
  {
    return m_registry;
  }

  void registerPeerCapabilities(const std::string &peerName, bool legacyFileClipboardSupported);

  void unregisterPeer(const std::string &peerName);

  bool peerSupportsLazyFile(const std::string &peerName) const;

  bool peerSupportsLazyFile(bool legacyFileClipboardSupported, const std::string &peerName) const;

  //! Recomputes lazy file flag from registry + connected peer names (primary / server).
  void syncLazyFileClipboard(const std::vector<std::string> &secondaryPeerNames);

  //! Client-side lazy flag when connected to a 1.9+ server (no peer registry).
  static void syncClientLazyFileClipboard(bool serverSupportsLazyFile, CapabilitySet localFileCapabilities);

  //! Process-wide lazy file read (only writer: sync* methods in this class).
  static bool lazyFileClipboardEnabled();

  //! Protocol 1.9 primary file offer (paths from OS pasteboard).
  bool tryHandlePrimaryFileOffer(ClipboardID id, uint32_t seqNum, const std::vector<std::string> &paths);

  //! `syncClipboards` file-offer branch for one clipboard slot; returns true to skip eager setClipboard.
  bool syncClipboardFileOffer(ClipboardID id);

  void handleFileFetchRequest(const Event &event);
  void handleFileFetchComplete(const Event &event);

  void enqueuePrimaryFileFetch(ClipboardID id, uint32_t seq, int itemIndex, IFilePromiseProvider::FetchDone done);

  void onFileClipboardOffer(BaseClientProxy *sender, ClipboardID id, uint32_t seq, const std::string &descriptor);
  void adoptMeshOutboundRelayedFileOffer(
      const std::string &ownerScreen, ClipboardID id, uint32_t seq, const std::string &descriptor
  );
  void onFileClipboardFetch(BaseClientProxy *client, ClipboardID id, uint32_t seq);
  void onFileClipboardChunk(
      BaseClientProxy *client, ClipboardID id, uint32_t seq, uint32_t entryIndex, uint64_t offset,
      const std::string &data
  );
  void onFileClipboardFinish(
      BaseClientProxy *client, ClipboardID id, uint32_t seq, uint32_t entryIndex, const std::string &digest
  );
  void onFileClipboardCancel(BaseClientProxy *client, ClipboardID id, uint32_t seq, uint8_t reasonByte);

  //! Server-side clipboard grab (ownership + file-offer supersede). Returns false if ignored.
  bool onClipboardGrabbed(BaseClientProxy *grabber, ClipboardID id, uint32_t seqNum);

  //! Owner updates clipboard content (eager text/image + file-offer supersede).
  bool onClipboardContentChanged(const BaseClientProxy *sender, ClipboardID id, uint32_t seqNum);

  void onPeerDisconnected(BaseClientProxy *client);

  //! Retries primary delayed-rendering file path reads (no timer/heuristic).
  void tryResolvePrimaryDelayedFilePaths(ClipboardID id);

  ClipboardPrimaryTransfer &primaryTransfer()
  {
    return m_transfer;
  }

  const ClipboardPrimaryTransfer &primaryTransfer() const
  {
    return m_transfer;
  }

  void shutdownTransfer()
  {
    m_transfer.shutdown();
  }

private:
  void installPrimaryFilePromise(ClipboardID id);

  bool peerSupportsLazyFile(const BaseClientProxy *client) const;

  CapabilityRegistry &m_registry;
  IClipboardHost &m_host;
  ClipboardPrimaryTransfer m_transfer;
};

} // namespace deskflow::clipboard