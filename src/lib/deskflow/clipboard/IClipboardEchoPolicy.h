/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/ClipboardTypes.h"

#include <cstdint>

namespace deskflow::clipboard {

class IClipboardEchoPolicy
{
public:
  virtual ~IClipboardEchoPolicy() = default;

  /// Remote content is about to be written to the local system clipboard.
  virtual void noteRemoteWrite(ClipboardID id, uint32_t seq) = 0;

  /// Watcher grab: true = echo — do not mark owned or send CLCH/CCLP.
  [[nodiscard]] virtual bool shouldSuppressGrab(ClipboardID id) const = 0;

  /// Confirmed local physical copy (not echo); clears suppression window.
  virtual void noteLocalGrab(ClipboardID id) = 0;
};

} // namespace deskflow::clipboard