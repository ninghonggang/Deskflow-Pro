/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include <QString>

namespace deskflow::mesh {

[[nodiscard]] bool isLocalLayoutAuthority();
[[nodiscard]] QString localMeshHostStableId();

} // namespace deskflow::mesh