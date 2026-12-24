/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/clipboard/IClipboardFilePort.h"

namespace deskflow::clipboard {

class NullClipboardFilePort final : public IClipboardFilePort
{
public:
  CapabilitySet capabilities() const override
  {
    return 0;
  }

  bool getFilePaths(ClipboardID, std::vector<std::string> &) const override
  {
    return false;
  }

  bool setFilePromise(const std::vector<std::string> &, std::shared_ptr<IFilePromiseProvider>) override
  {
    return false;
  }

  void clearFilePromise() override
  {
  }

  bool promiseActive() const override
  {
    return false;
  }
};

} // namespace deskflow::clipboard