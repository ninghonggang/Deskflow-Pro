/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/ClipboardTypes.h"
#include "deskflow/clipboard/CapabilityFlags.h"
#include "deskflow/clipboard/IFilePromiseProvider.h"

#include <memory>
#include <string>
#include <vector>

namespace deskflow::clipboard {

//! OS clipboard file port (hexagonal adapter target).
class IClipboardFilePort
{
public:
  virtual ~IClipboardFilePort() = default;

  virtual CapabilitySet capabilities() const = 0;

  virtual bool supports() const
  {
    return hasAll(capabilities(), kPlatformFileRead);
  }

  virtual bool getFilePaths(ClipboardID id, std::vector<std::string> &paths) const = 0;

  virtual bool setFilePromise(
      const std::vector<std::string> &itemNames, std::shared_ptr<IFilePromiseProvider> provider
  ) = 0;

  virtual void clearFilePromise() = 0;

  //! True while a lazy file promise is installed and must not steal server ownership via grab.
  virtual bool promiseActive() const = 0;
};

} // namespace deskflow::clipboard