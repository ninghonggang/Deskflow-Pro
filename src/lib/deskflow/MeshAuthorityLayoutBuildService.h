/*
 * Deskflow-Pro — authority layout build from persisted settings (app glue, not mesh domain).
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/mesh/ScreenLayout.h"

namespace deskflow::mesh {

[[nodiscard]] ScreenLayout buildAuthorityLayoutFromSettings(quint64 revisionBumpFromStore = 0);

} // namespace deskflow::mesh