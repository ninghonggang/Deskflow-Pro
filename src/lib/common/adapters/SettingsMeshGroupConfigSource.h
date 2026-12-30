/*
 * Deskflow-Pro — QSettings @ref IMeshGroupConfigSource adapter
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/mesh/IMeshGroupConfigSource.h"

namespace deskflow::common::adapters {

class SettingsMeshGroupConfigSource final : public deskflow::mesh::IMeshGroupConfigSource
{
public:
  void migrateLegacyMeshSettings() override;
  [[nodiscard]] deskflow::mesh::MeshGroupSnapshot loadSnapshot() override;
  [[nodiscard]] deskflow::mesh::StaticNodeRegistry buildRegistry(const deskflow::mesh::ILocalAddressProbe &probe) override;
  [[nodiscard]] deskflow::mesh::MeshGroupConfigView loadConfigView(const deskflow::mesh::ILocalAddressProbe &probe) override;
  [[nodiscard]] QString connectionStrategyId(bool defaultSymmetricWhenEmpty) override;
};

[[nodiscard]] deskflow::mesh::IMeshGroupConfigSource &meshGroupConfigSource();

} // namespace deskflow::common::adapters