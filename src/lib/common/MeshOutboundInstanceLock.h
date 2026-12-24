/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include <QString>

namespace deskflow::mesh {

/** One mesh-outbound `deskflow-core client --new-instance -s <ini>` per settings file. */
QString outboundInstanceLockPath(const QString &settingsFilePath);

bool isOutboundInstanceLockHeld(const QString &settingsFilePath);

} // namespace deskflow::mesh