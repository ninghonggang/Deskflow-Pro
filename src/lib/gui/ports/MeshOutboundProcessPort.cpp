/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "ports/IMeshOutboundLauncher.h"

#include "core/MeshOutboundProcess.h"

namespace deskflow::gui::ports {

MeshOutboundProcessPort::MeshOutboundProcessPort(deskflow::gui::MeshOutboundProcess &process) : m_process(process)
{
}

bool MeshOutboundProcessPort::isRunning() const
{
  return m_process.isRunning();
}

bool MeshOutboundProcessPort::isPeerConnected() const
{
  return m_process.isPeerConnected();
}

void MeshOutboundProcessPort::start(const QString &settingsFilePath)
{
  m_process.start(settingsFilePath);
}

void MeshOutboundProcessPort::stop()
{
  m_process.stop();
}

void MeshOutboundProcessPort::notePeerLinkEstablished()
{
  m_process.notePeerLinkEstablished();
}

} // namespace deskflow::gui::ports