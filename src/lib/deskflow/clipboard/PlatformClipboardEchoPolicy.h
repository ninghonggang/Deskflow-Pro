/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/clipboard/IClipboardEchoPolicy.h"
#include "deskflow/clipboard/TimeWindowEchoPolicy.h"

#include <functional>
#include <memory>

namespace deskflow::clipboard {

/// Client/server core: time window + optional platform-owned-clipboard OR gate.
class PlatformClipboardEchoPolicy final : public IClipboardEchoPolicy
{
public:
  using OwnedByDeskflowFn = std::function<bool()>;

  explicit PlatformClipboardEchoPolicy(OwnedByDeskflowFn ownedByDeskflow = {});

  void noteRemoteWrite(ClipboardID id, uint32_t seq) override;
  [[nodiscard]] bool shouldSuppressGrab(ClipboardID id) const override;
  void noteLocalGrab(ClipboardID id) override;

private:
  TimeWindowEchoPolicy m_window;
  OwnedByDeskflowFn m_ownedByDeskflow;
};

std::unique_ptr<IClipboardEchoPolicy> makeProcessClipboardEchoPolicy();

} // namespace deskflow::clipboard