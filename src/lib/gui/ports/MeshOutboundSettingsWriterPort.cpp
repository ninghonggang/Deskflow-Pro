/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "ports/IMeshOutboundSettingsWriter.h"

#include "common/Settings.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSettings>
#include <QStandardPaths>

namespace deskflow::gui::ports {

namespace {

QString meshOutboundTlsDirForSettings(const QString &outboundSettingsPath)
{
  const auto meshTlsDir = QFileInfo(outboundSettingsPath).absolutePath() + QStringLiteral("/tls");
  QDir().mkpath(meshTlsDir);
  return meshTlsDir;
}

QString syncMeshOutboundTlsFiles(const QString &outboundSettingsPath, const QString &certificateSourcePath)
{
  const auto meshTlsDir = meshOutboundTlsDirForSettings(outboundSettingsPath);

  const auto copyIfSourceExists = [&](const QString &sourcePath) {
    if (sourcePath.isEmpty() || !QFile::exists(sourcePath)) {
      return;
    }
    const auto destPath = meshTlsDir + QLatin1Char('/') + QFileInfo(sourcePath).fileName();
    QFile::remove(destPath);
    QFile::copy(sourcePath, destPath);
  };

  copyIfSourceExists(Settings::tlsTrustedServersDb());
  copyIfSourceExists(Settings::tlsTrustedClientsDb());

  QString certPath = certificateSourcePath;
  if (certPath.isEmpty()) {
    certPath = Settings::value(Settings::Security::Certificate).toString();
  }
  if (!certPath.isEmpty() && QFile::exists(certPath)) {
    const QString leaf = QFileInfo(certPath).fileName();
    const QString destCert = meshTlsDir + QLatin1Char('/') + leaf;
    QFile::remove(destCert);
    QFile::copy(certPath, destCert);
    return destCert;
  }
  return certPath;
}

void copySecurityAndIdentity(QSettings &dest, const QSettings &src)
{
  const QStringList keys = src.allKeys();
  for (const auto &key : keys) {
    if (key.startsWith(QStringLiteral("security/")) || key.startsWith(QStringLiteral("core/computerName")) ||
        key.startsWith(QStringLiteral("core/useHooks")) || key.startsWith(QStringLiteral("core/display")) ||
        (key.startsWith(QStringLiteral("client/")) && key != QStringLiteral("client/autoServerDiscovery")) ||
        key.startsWith(QStringLiteral("pairing/"))) {
      dest.setValue(key, src.value(key));
    }
  }
}

QString resolveOutboundCertificatePath()
{
  QString certPath = Settings::value(Settings::Security::Certificate).toString();
  const QString proSibling =
      QFileInfo(certPath).absolutePath() + QStringLiteral("/deskflow-pro.pem");
  if ((certPath.endsWith(QStringLiteral("/deskflow.pem")) || certPath.endsWith(QStringLiteral("\\deskflow.pem"))) &&
      QFile::exists(proSibling)) {
    certPath = proSibling;
  }
  return certPath;
}

} // namespace

QString MeshOutboundSettingsWriterPort::settingsFilePath() const
{
#if defined(Q_OS_WIN)
  return QDir::homePath() + QStringLiteral("/mesh-outbound-client.ini");
#else
  const auto dir = QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
  QDir().mkpath(dir);
  return dir + QStringLiteral("/mesh-outbound-client.ini");
#endif
}

QString MeshOutboundSettingsWriterPort::writeClientSettings(const QString &peerHost) const
{
  const auto path = settingsFilePath();
  const QSettings mainSettings(Settings::settingsFile(), QSettings::IniFormat);

  QSettings outbound(path, QSettings::IniFormat);
  outbound.clear();
  copySecurityAndIdentity(outbound, mainSettings);
  const QString certSource = resolveOutboundCertificatePath();
  outbound.setValue(Settings::Core::MeshOutboundSession, true);
  outbound.setValue(Settings::Pairing::SymmetricMeshEnabled, true);

  outbound.setValue(Settings::Core::CoreMode, static_cast<int>(Settings::CoreMode::Client));
  outbound.setValue(Settings::Client::RemoteHost, peerHost);
  outbound.setValue(Settings::Client::AutoServerDiscovery, false);
#if defined(Q_OS_WIN)
  outbound.setValue(Settings::Log::ToFile, true);
  outbound.setValue(Settings::Log::File, QDir::home().filePath(QStringLiteral("mesh-outbound-core.log")));
  outbound.setValue(Settings::Log::Level, QStringLiteral("Info"));
#else
  outbound.setValue(Settings::Log::ToFile, false);
#endif
  const QString certPath = syncMeshOutboundTlsFiles(path, certSource);
  outbound.setValue(Settings::Security::Certificate, certPath);
  outbound.sync();

#if defined(Q_OS_WIN)
  const QString legacyGuiDir =
      QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
  if (!legacyGuiDir.isEmpty() && legacyGuiDir != QFileInfo(path).absolutePath()) {
    QDir().mkpath(legacyGuiDir);
    const auto legacyIni = legacyGuiDir + QStringLiteral("/mesh-outbound-client.ini");
    QFile::remove(legacyIni);
    QFile::copy(path, legacyIni);
    const QString legacyCert = syncMeshOutboundTlsFiles(legacyIni, certSource);
    QSettings legacySettings(legacyIni, QSettings::IniFormat);
    legacySettings.setValue(Settings::Security::Certificate, legacyCert);
    legacySettings.sync();
  }
#endif

  return path;
}

void MeshOutboundSettingsWriterPort::syncTlsMaterialToOutboundSession() const
{
  (void)syncMeshOutboundTlsFiles(settingsFilePath(), resolveOutboundCertificatePath());
}

IMeshOutboundSettingsWriter &meshOutboundSettingsWriter()
{
  static MeshOutboundSettingsWriterPort kWriter;
  return kWriter;
}

} // namespace deskflow::gui::ports