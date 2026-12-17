/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/ClipboardTypes.h"
#include "deskflow/clipboard/CapabilityFlags.h"

#include <functional>
#include <string>
#include <vector>

namespace deskflow::clipboard {

//! OS clipboard file port (hexagonal adapter target).
class IClipboardFilePort
{
public:
  using FilePromiseFetch = std::function<std::vector<std::string>(int itemIndex)>;

  virtual ~IClipboardFilePort() = default;

  virtual CapabilitySet capabilities() const = 0;

  virtual bool supports() const
  {
    return hasAll(capabilities(), kPlatformFileRead);
  }

  virtual bool getFilePaths(ClipboardID id, std::vector<std::string> &paths) const = 0;

  virtual bool setFilePromise(const std::vector<std::string> &itemNames, FilePromiseFetch fetch) = 0;

  virtual void clearFilePromise() = 0;
};

} // namespace deskflow::clipboard