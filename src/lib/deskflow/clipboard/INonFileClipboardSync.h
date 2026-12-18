/*
 * Deskflow-Pro — eager text/image clipboard sync port (MB-CL1)
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/ClipboardTypes.h"

#include <cstddef>

class BaseClientProxy;
class IClipboard;

namespace deskflow::clipboard {

/** Pushes marshalled non-file clipboard slots to the active client (Barrier wire). */
class INonFileClipboardSync
{
public:
  virtual ~INonFileClipboardSync() = default;
  virtual void pushToActive(
      BaseClientProxy *activeClient, ClipboardID id, const IClipboard &clipboard, std::size_t maximumSizeKb
  ) const = 0;
};

} // namespace deskflow::clipboard