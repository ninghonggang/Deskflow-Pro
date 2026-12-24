/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/clipboard/IClipboardFilePort.h"

#include <memory>
#include <vector>

class IPlatformComputer;
class MSWindowsComputer;

namespace deskflow::clipboard {

//! Windows file-clipboard port; delayed HDROP logic remains coordinated by MSWindowsComputer.
class MSWindowsClipboardFileAdapter final : public IClipboardFilePort
{
public:
  explicit MSWindowsClipboardFileAdapter(MSWindowsComputer *owner);

  CapabilitySet capabilities() const override
  {
    return kLocalWinFileCapabilities;
  }

  bool getFilePaths(ClipboardID id, std::vector<std::string> &paths) const override;

  bool setFilePromise(
      const std::vector<std::string> &itemNames, std::shared_ptr<IFilePromiseProvider> provider
  ) override;

  void clearFilePromise() override;

  bool promiseActive() const override;

private:
  MSWindowsComputer *m_owner;
};

std::unique_ptr<IClipboardFilePort> createMSWindowsClipboardFilePort(IPlatformComputer *computer);

} // namespace deskflow::clipboard