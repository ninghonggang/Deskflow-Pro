/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include <cstdint>

namespace deskflow::platform::win {

inline bool shouldForceReleaseStuckModifier(const int32_t syntheticKeyCount, const bool osReportsDown)
{
  return syntheticKeyCount > 0 && osReportsDown;
}

} // namespace deskflow::platform::win