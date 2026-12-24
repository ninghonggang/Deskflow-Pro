/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/clipboard/IClipboardFilePort.h"

#include <cstdint>
#include <functional>
#include <string>
#include <memory>
#include <vector>

class IPlatformComputer;
class OSXComputer;

namespace deskflow::clipboard {

//! macOS file-clipboard adapter (phase machine + paste fulfillment). Internal to OSXComputer.
class OSXClipboardFileAdapter final : public IClipboardFilePort
{
public:
  enum class Phase : uint8_t
  {
    Normal,
    AwaitingRemotePaste,
    IgnoringOwnPasteboardWrite,
  };

  explicit OSXClipboardFileAdapter(OSXComputer *owner);

  CapabilitySet capabilities() const override
  {
    return kLocalMacFileCapabilities;
  }

  bool getFilePaths(ClipboardID id, std::vector<std::string> &paths) const override;

  bool setFilePromise(
      const std::vector<std::string> &itemNames, std::shared_ptr<IFilePromiseProvider> provider
  ) override;

  void clearFilePromise() override;

  bool promiseActive() const override;

  void markOwnPasteboardWriteCompleted();

  //! Called from clipboard poll before ClipboardGrabbed. Returns false to stop processing this poll.
  bool advancePollPhase(int64_t changeCount);

  void beginFulfillPendingPasteForEventTap(std::function<void(bool ok)> done);

  bool hasPendingPasteOffer() const;

  Phase phase() const
  {
    return m_phase;
  }

  static const char *phaseName(Phase phase);

  void setPathProvider(std::function<std::vector<std::string>(ClipboardID)> provider)
  {
    m_pathProvider = std::move(provider);
  }

private:
  void resetRemoteOfferState();

  OSXComputer *m_owner;
  Phase m_phase = Phase::Normal;
  int64_t m_remoteOfferBaselineChangeCount = 0;
  int64_t m_ownWriteChangeCount = 0;
  int m_ignoreClipboardChangeCount = 0;
  std::function<std::vector<std::string>(ClipboardID)> m_pathProvider;

  struct PromiseContext;
  std::unique_ptr<PromiseContext> m_promiseContext;
};

//! Factory for static clipboard module (keeps AppKit out of deskflow/clipboard/*).
std::unique_ptr<IClipboardFilePort> createOSXClipboardFilePort(IPlatformComputer *computer);

} // namespace deskflow::clipboard