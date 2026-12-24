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

/** True when `-s` path is the symmetric mesh outbound client ini (not the primary GUI core). */
bool isMeshOutboundSettingsFile(const QString &settingsFilePath);

} // namespace deskflow::mesh