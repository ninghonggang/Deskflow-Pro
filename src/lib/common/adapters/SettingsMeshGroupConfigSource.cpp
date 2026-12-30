/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "common/adapters/SettingsMeshGroupConfigSource.h"

#include "common/adapters/SettingsMeshGroupSource.h"

namespace deskflow::common::adapters {

void SettingsMeshGroupConfigSource::migrateLegacyMeshSettings()
{
  SettingsMeshGroupSource::migrateLegacyMeshSettings();
}

deskflow::mesh::MeshGroupSnapshot SettingsMeshGroupConfigSource::loadSnapshot()
{
  return SettingsMeshGroupSource::loadSnapshot();
}

deskflow::mesh::StaticNodeRegistry SettingsMeshGroupConfigSource::buildRegistry(
    const deskflow::mesh::ILocalAddressProbe &probe
)
{
  return SettingsMeshGroupSource::buildRegistry(probe);
}

deskflow::mesh::MeshGroupConfigView SettingsMeshGroupConfigSource::loadConfigView(
    const deskflow::mesh::ILocalAddressProbe &probe
)
{
  return SettingsMeshGroupSource::loadConfigView(probe);
}

QString SettingsMeshGroupConfigSource::connectionStrategyId(bool defaultSymmetricWhenEmpty)
{
  return SettingsMeshGroupSource::connectionStrategyId(defaultSymmetricWhenEmpty);
}

deskflow::mesh::IMeshGroupConfigSource &meshGroupConfigSource()
{
  static SettingsMeshGroupConfigSource kSource;
  return kSource;
}

} // namespace deskflow::common::adapters