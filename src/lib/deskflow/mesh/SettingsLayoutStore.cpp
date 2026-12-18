/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/mesh/SettingsLayoutStore.h"

#include "common/Settings.h"
#include "deskflow/mesh/LayoutJsonCodec.h"
#include "deskflow/mesh/MeshLayoutNotify.h"

namespace deskflow::mesh {

std::optional<ScreenLayout> SettingsLayoutStore::currentLayout() const
{
  return LayoutJsonCodec::parse(Settings::value(Settings::Pairing::MeshAuthorityLayoutJson).toString());
}

quint64 SettingsLayoutStore::revision() const
{
  return static_cast<quint64>(Settings::value(Settings::Pairing::MeshLayoutRevision).toULongLong());
}

void SettingsLayoutStore::applyAuthorityLayout(const ScreenLayout &layout)
{
  const QString json = LayoutJsonCodec::serialize(layout);
  Settings::setValue(Settings::Pairing::MeshAuthorityLayoutJson, json);
  Settings::setValue(Settings::Pairing::MeshLayoutRevision, QString::number(layout.revision));
  Settings::setValue(Settings::Pairing::MeshLayoutModifiedAtUtcMs, QString::number(layout.modifiedAtUtcMs));
  Settings::setValue(Settings::Pairing::MeshLayoutEditSource,
                     QString::number(static_cast<int>(layout.editSource)));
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

} // namespace deskflow::mesh