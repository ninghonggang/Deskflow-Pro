/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "ports/IMeshOutboundInstanceLock.h"

#include "common/MeshOutboundInstanceLock.h"

namespace deskflow::gui::ports {

QString MeshOutboundInstanceLockPort::lockPath(const QString &settingsFilePath) const
{
  return deskflow::mesh::outboundInstanceLockPath(settingsFilePath);
}

bool MeshOutboundInstanceLockPort::isLockHeld(const QString &settingsFilePath) const
{
  return deskflow::mesh::isOutboundInstanceLockHeld(settingsFilePath);
}

IMeshOutboundInstanceLock &meshOutboundInstanceLock()
{
  static MeshOutboundInstanceLockPort kPort;
  return kPort;
}

} // namespace deskflow::gui::ports