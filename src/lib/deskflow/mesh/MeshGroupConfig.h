/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/mesh/StaticNodeRegistry.h"

#include <optional>

namespace deskflow::mesh {

struct MeshGroupConfigView
{
  std::optional<bool> symmetricMeshEnabled;
  bool hasGroupKey = false;
  StaticNodeRegistry registry;
};

} // namespace deskflow::mesh