/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/ClipboardTypes.h"

#include <array>
#include <chrono>
#include <cstdint>
#include <functional>

namespace deskflow::clipboard {

class ClipboardChangeNotifier
{
public:
  using Clock = std::function<int64_t()>;

  explicit ClipboardChangeNotifier(uint32_t windowMs = 200, Clock clock = {});

  bool shouldNotify(ClipboardID lane, uint32_t seq);
  void reset();

private:
  static int64_t steadyClockMs();

  uint32_t m_windowMs;
  Clock m_clock;
  struct Entry
  {
    uint32_t seq = 0;
    int64_t firstMs = 0;
  };
  std::array<Entry, kClipboardEnd> m_entries{};
};

} // namespace deskflow::clipboard