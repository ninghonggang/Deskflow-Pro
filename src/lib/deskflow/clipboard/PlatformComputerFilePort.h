/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/IPlatformComputer.h"
#include "deskflow/clipboard/IClipboardFilePort.h"

namespace deskflow::clipboard {

//! Bridges legacy IPlatformComputer file hooks to IClipboardFilePort.
class PlatformComputerFilePort final : public IClipboardFilePort
{
public:
  PlatformComputerFilePort(IPlatformComputer *computer, CapabilitySet platformCaps);

  CapabilitySet capabilities() const override
  {
    return m_platformCaps;
  }

  bool getFilePaths(ClipboardID id, std::vector<std::string> &paths) const override;

  bool setFilePromise(const std::vector<std::string> &itemNames, FilePromiseFetch fetch) override;

  void clearFilePromise() override;

private:
  IPlatformComputer *m_computer;
  CapabilitySet m_platformCaps;
};

} // namespace deskflow::clipboard