/*
 * Deskflow-Pro — authoritative virtual monitor layout (ShareMouse-style)
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/mesh/ScreenLayout.h"

namespace deskflow::mesh {

/** Build layout: display tiles per monitor + one mesh computer anchor per group peer. */
ScreenLayout buildAuthorityLayoutFromEnvironment(quint64 revisionBumpFromStore = 0);

} // namespace deskflow::mesh