/*
 * Deskflow-Pro — cross-process mesh layout notify (W-02 / M2-4)
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include <QString>

namespace deskflow::mesh {

/** Path to a stamp file GUI watches when layout cache changes on disk. */
[[nodiscard]] QString meshLayoutNotifyStampPath();

/** Persist layout JSON + revision to main GUI settings (mirrors from mesh-outbound ini). */
void mirrorAuthorityLayoutToMainSettings(const QString &layoutJson, quint64 revision);

/** Tell GUI (+ optional core IPC) that authority layout changed. */
void notifyMeshAuthorityLayoutChanged(quint64 revision, const QString &layoutJson);

} // namespace deskflow::mesh