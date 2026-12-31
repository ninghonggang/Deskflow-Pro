/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/clipboard/IClipboardEchoPolicy.h"
#include "deskflow/clipboard/TimeWindowEchoPolicy.h"

#include <memory>

namespace deskflow::clipboard {

/// Client/server core: time-window echo suppression after remote writes (500ms default).
class PlatformClipboardEchoPolicy final : public IClipboardEchoPolicy
{
public:
  PlatformClipboardEchoPolicy() = default;

  void noteRemoteWrite(ClipboardID id, uint32_t seq) override;
  [[nodiscard]] bool shouldSuppressGrab(ClipboardID id) const override;
  void noteLocalGrab(ClipboardID id) override;

private:
  TimeWindowEchoPolicy m_window;
};

std::unique_ptr<IClipboardEchoPolicy> makeProcessClipboardEchoPolicy();

} // namespace deskflow::clipboard