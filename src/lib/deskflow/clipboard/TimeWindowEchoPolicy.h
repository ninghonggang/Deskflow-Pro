/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/clipboard/IClipboardEchoPolicy.h"

#include <array>
#include <chrono>
#include <cstdint>
#include <functional>

namespace deskflow::clipboard {

class TimeWindowEchoPolicy final : public IClipboardEchoPolicy
{
public:
  using Clock = std::function<int64_t()>;

  explicit TimeWindowEchoPolicy(int64_t windowMs = 500, Clock clock = {});

  void noteRemoteWrite(ClipboardID id, uint32_t seq) override;
  [[nodiscard]] bool shouldSuppressGrab(ClipboardID id) const override;
  void noteLocalGrab(ClipboardID id) override;

private:
  static int64_t defaultClockMs();

  int64_t m_windowMs;
  Clock m_clock;
  std::array<int64_t, kClipboardEnd> m_suppressUntilMs{};
  std::array<uint32_t, kClipboardEnd> m_lastRemoteSeq{};
};

} // namespace deskflow::clipboard