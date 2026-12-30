/*
 * Deskflow-Pro — mesh group/registry from persistence (mesh domain port)
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/mesh/ILocalAddressProbe.h"
#include "deskflow/mesh/MeshGroupConfig.h"
#include "deskflow/mesh/MeshGroupSnapshot.h"
#include "deskflow/mesh/StaticNodeRegistry.h"

namespace deskflow::mesh {

class IMeshGroupConfigSource
{
public:
  virtual ~IMeshGroupConfigSource() = default;

  virtual void migrateLegacyMeshSettings() = 0;
  [[nodiscard]] virtual MeshGroupSnapshot loadSnapshot() = 0;
  [[nodiscard]] virtual StaticNodeRegistry buildRegistry(const ILocalAddressProbe &probe) = 0;
  [[nodiscard]] virtual MeshGroupConfigView loadConfigView(const ILocalAddressProbe &probe) = 0;
  [[nodiscard]] virtual QString connectionStrategyId(bool defaultSymmetricWhenEmpty) = 0;
};

} // namespace deskflow::mesh