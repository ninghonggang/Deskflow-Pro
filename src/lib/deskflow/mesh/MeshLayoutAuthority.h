/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/mesh/MeshTypes.h"

#include <QString>

namespace deskflow::mesh {

class IScreenIdentity;

[[nodiscard]] QString localMeshHostStableId(IScreenIdentity *screenIdentity = nullptr);
[[nodiscard]] bool isLocalLayoutAuthority(const MeshRuntimePlan &plan, const QString &localScreenName,
                                          const QString &localStableId);

} // namespace deskflow::mesh