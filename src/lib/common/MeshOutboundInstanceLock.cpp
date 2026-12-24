/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "common/MeshOutboundInstanceLock.h"

#include <QCryptographicHash>
#include <QDir>
#include <QFileInfo>
#include <QLockFile>

namespace deskflow::mesh {

QString outboundInstanceLockPath(const QString &settingsFilePath)
{
  const auto absolute = QFileInfo(settingsFilePath).absoluteFilePath();
  const auto id =
      QString::fromLatin1(QCryptographicHash::hash(absolute.toUtf8(), QCryptographicHash::Sha256).toHex());
  return QDir::temp().filePath(QStringLiteral("deskflow-mesh-%1.lock").arg(id));
}

bool isOutboundInstanceLockHeld(const QString &settingsFilePath)
{
  const QString lockPath = outboundInstanceLockPath(settingsFilePath);
  QLockFile probe(lockPath);
  probe.setStaleLockTime(0);
  if (probe.tryLock(0)) {
    probe.unlock();
    return false;
  }
  return true;
}

bool isMeshOutboundSettingsFile(const QString &settingsFilePath)
{
  return QFileInfo(settingsFilePath).fileName().compare(
             QStringLiteral("mesh-outbound-client.ini"), Qt::CaseInsensitive
         ) == 0;
}

} // namespace deskflow::mesh