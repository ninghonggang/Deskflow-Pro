/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/mesh/ILocalAddressProbe.h"
#include "deskflow/mesh/MeshGroupConfig.h"
#include "deskflow/mesh/MeshGroupSnapshot.h"
#include "deskflow/mesh/StaticNodeRegistry.h"

#include <QString>

namespace deskflow::common::adapters {

class SettingsMeshGroupSource
{
public:
  static void migrateLegacyMeshSettings();

  [[nodiscard]] static deskflow::mesh::MeshGroupSnapshot loadSnapshot();
  [[nodiscard]] static deskflow::mesh::StaticNodeRegistry buildRegistry(const deskflow::mesh::ILocalAddressProbe &probe);
  [[nodiscard]] static deskflow::mesh::MeshGroupConfigView loadConfigView(const deskflow::mesh::ILocalAddressProbe &probe);

  [[nodiscard]] static QString connectionStrategyId(bool defaultSymmetricWhenEmpty);
};

} // namespace deskflow::common::adapters