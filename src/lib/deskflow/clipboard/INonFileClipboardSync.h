/*
 * Deskflow-Pro — Clipboard text (and rich text) sync port (eager; not file lazy path)
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/IClipboard.h"

#include <string>

namespace deskflow::clipboard {

/** Wire + OS adapter for non-file clipboard payloads. */
class INonFileClipboardSync
{
public:
  virtual ~INonFileClipboardSync() = default;

  virtual void onLocalClipboardChanged(ClipboardID id, const IClipboard *clipboard) = 0;
  virtual void applyRemoteClipboard(ClipboardID id, const std::string &marshalledPayload) = 0;
};

} // namespace deskflow::clipboard