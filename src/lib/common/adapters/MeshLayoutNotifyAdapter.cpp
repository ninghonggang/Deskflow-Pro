/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "common/adapters/MeshLayoutNotifyAdapter.h"

#include "common/Settings.h"
#include "deskflow/ipc/CoreIpc.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSettings>
#include <QStandardPaths>

namespace deskflow::common::adapters {

namespace {

constexpr auto kNotifyFileName = "mesh-layout-notify";

QString mainSettingsPathAdjacentToCurrent()
{
  const auto current = Settings::settingsFile();
  if (!Settings::value(Settings::Core::MeshOutboundSession).toBool()) {
    return current;
  }
#if defined(Q_OS_WIN)
  // Mesh-outbound ini lives in %USERPROFILE%; GUI settings are under AppData\Roaming\Deskflow Pro.
  if (QFile::exists(Settings::UserSettingFile)) {
    return Settings::UserSettingFile;
  }
#endif
  const QDir dir = QFileInfo(current).absoluteDir();
  const QStringList entries = dir.entryList({QStringLiteral("*.ini"), QStringLiteral("*.conf")}, QDir::Files);
  for (const auto &name : entries) {
    QSettings probe(dir.absoluteFilePath(name), QSettings::IniFormat);
    if (probe.value(Settings::Core::MeshOutboundSession).toBool()) {
      continue;
    }
    return dir.absoluteFilePath(name);
  }
  return Settings::UserSettingFile;
}

void writeNotifyStamp(quint64 revision)
{
  const auto dir = QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
  QDir().mkpath(dir);
  QFile file(dir + QLatin1Char('/') + QLatin1String(kNotifyFileName));
  if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
    return;
  }
  file.write(QByteArray::number(revision));
  file.close();
}

} // namespace

QString meshLayoutNotifyStampPath()
{
  const auto dir = QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
  return dir + QLatin1Char('/') + QLatin1String(kNotifyFileName);
}

void mirrorAuthorityLayoutToMainSettings(const QString &layoutJson, quint64 revision)
{
  const auto mainPath = mainSettingsPathAdjacentToCurrent();
  if (mainPath.isEmpty() || mainPath == Settings::settingsFile()) {
    return;
  }
  QSettings mainSettings(mainPath, QSettings::IniFormat);
  mainSettings.setValue(Settings::Pairing::MeshAuthorityLayoutJson, layoutJson);
  mainSettings.setValue(Settings::Pairing::MeshLayoutRevision, QString::number(revision));
  mainSettings.sync();
}

void notifyMeshAuthorityLayoutChanged(quint64 revision, const QString &layoutJson)
{
  mirrorAuthorityLayoutToMainSettings(layoutJson, revision);
  writeNotifyStamp(revision);
  ipcSendMeshAuthorityLayout(revision, layoutJson);
}

} // namespace deskflow::common::adapters