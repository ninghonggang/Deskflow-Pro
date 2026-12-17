/*
 * Deskflow-Pro — read group key from settings (G5 wire prep)
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include <QString>

namespace deskflow::pairing {

[[nodiscard]] QString normalizedGroupKeyFromSettings();
[[nodiscard]] bool hasConfiguredGroupKey();

} // namespace deskflow::pairing