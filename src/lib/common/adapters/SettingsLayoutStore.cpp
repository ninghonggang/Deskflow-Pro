/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "common/adapters/SettingsLayoutStore.h"

#include "common/adapters/MeshLayoutNotifyAdapter.h"
#include "common/Settings.h"
#include "deskflow/mesh/LayoutJsonCodec.h"

namespace deskflow::common::adapters {

std::optional<deskflow::mesh::ScreenLayout> SettingsLayoutStore::currentLayout() const
{
  return deskflow::mesh::LayoutJsonCodec::parse(Settings::value(Settings::Pairing::MeshAuthorityLayoutJson).toString());
}

quint64 SettingsLayoutStore::revision() const
{
  return static_cast<quint64>(Settings::value(Settings::Pairing::MeshLayoutRevision).toULongLong());
}

void SettingsLayoutStore::applyAuthorityLayout(const deskflow::mesh::ScreenLayout &layout)
{
  const QString json = deskflow::mesh::LayoutJsonCodec::serialize(layout);
  Settings::setValue(Settings::Pairing::MeshAuthorityLayoutJson, json);
  Settings::setValue(Settings::Pairing::MeshLayoutRevision, QString::number(layout.revision));
  Settings::setValue(Settings::Pairing::MeshLayoutModifiedAtUtcMs, QString::number(layout.modifiedAtUtcMs));
  Settings::setValue(
      Settings::Pairing::MeshLayoutEditSource, QString::number(static_cast<int>(layout.editSource))
  );
  Settings::save();
  notifyMeshAuthorityLayoutChanged(layout.revision, json);
}

void SettingsLayoutStore::clear()
{
  Settings::setValue(Settings::Pairing::MeshAuthorityLayoutJson, QString());
  Settings::setValue(Settings::Pairing::MeshLayoutRevision, QStringLiteral("0"));
  Settings::setValue(Settings::Pairing::MeshLayoutModifiedAtUtcMs, QStringLiteral("0"));
  Settings::setValue(Settings::Pairing::MeshLayoutEditSource, QStringLiteral("0"));
}

} // namespace deskflow::common::adapters