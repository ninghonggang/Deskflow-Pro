/*
 * Deskflow-Pro — read group key from settings (G5 wire prep)
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include <QString>

namespace deskflow::pairing {

[[nodiscard]] QString normalizedGroupKeyFromSettings();
[[nodiscard]] bool hasConfiguredGroupKey();

/** G2: same non-empty group key ⇒ trust peer TLS cert (encryption stays on; no per-machine fingerprint list). */
[[nodiscard]] bool meshGroupKeyTrustsPeerCertificate();

} // namespace deskflow::pairing