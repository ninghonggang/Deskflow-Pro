/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/clipboard/IClipboardFilePort.h"

#include <memory>

namespace deskflow::clipboard {

//! Fault firewall: extension/port failures degrade to false/no-op, not core crashes.
class SafeClipboardFilePort final : public IClipboardFilePort
{
public:
  explicit SafeClipboardFilePort(std::unique_ptr<IClipboardFilePort> inner);

  CapabilitySet capabilities() const override;

  bool supports() const override;

  bool getFilePaths(ClipboardID id, std::vector<std::string> &paths) const override;

  bool setFilePromise(
      const std::vector<std::string> &itemNames, std::shared_ptr<IFilePromiseProvider> provider
  ) override;

  void clearFilePromise() override;

  bool promiseActive() const override;

private:
  std::unique_ptr<IClipboardFilePort> m_inner;
};

} // namespace deskflow::clipboard