/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include <QString>

namespace deskflow::common::adapters {

[[nodiscard]] QString meshLayoutNotifyStampPath();

void mirrorAuthorityLayoutToMainSettings(const QString &layoutJson, quint64 revision);

void notifyMeshAuthorityLayoutChanged(quint64 revision, const QString &layoutJson);

} // namespace deskflow::common::adapters