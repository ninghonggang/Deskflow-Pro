/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/ClipboardTypes.h"

#include <array>
#include <cstdint>

namespace deskflow::clipboard {

class ClipboardSequenceSource
{
public:
  uint32_t next(ClipboardID lane);
  [[nodiscard]] uint32_t current(ClipboardID lane) const;
  void adopt(ClipboardID lane, uint32_t seq);

private:
  std::array<uint32_t, kClipboardEnd> m_seq{};
};

class ClipboardSequenceValidator
{
public:
  bool accept(ClipboardID lane, uint32_t seq);
  void reset();

private:
  std::array<uint32_t, kClipboardEnd> m_last{};
};

} // namespace deskflow::clipboard