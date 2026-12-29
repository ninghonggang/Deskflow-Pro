/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include <cstdint>

namespace deskflow::platform::win {

enum class FilePromisePhase : uint8_t
{
  Normal = 0,
  OfferInstalled,
  Fetching,
  Staged,
  Rendered,
  Failed,
  Cancelled,
};

//! Window-thread gate before applying worker "offer installed" completion.
inline bool shouldAcceptFilePromiseOfferInstalled(
    const uint32_t messageGeneration,
    const uint32_t currentGeneration,
    const FilePromisePhase phase
)
{
  if (messageGeneration != currentGeneration) {
    return false;
  }
  return phase == FilePromisePhase::Normal || phase == FilePromisePhase::OfferInstalled;
}

} // namespace deskflow::platform::win