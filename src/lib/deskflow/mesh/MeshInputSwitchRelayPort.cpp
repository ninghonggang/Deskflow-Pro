/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/mesh/IMeshInputSwitchRelayPort.h"

#include "deskflow/ipc/IGuiCoreIpcPort.h"

namespace deskflow::mesh {

void GuiIpcMeshInputSwitchRelayPort::relaySwitchToRemotePeer(const QString &targetScreenName)
{
  deskflow::ipc::guiCoreIpcPort().sendMeshRelayInputSwitchHint(targetScreenName);
}

IMeshInputSwitchRelayPort &meshInputSwitchRelayPort()
{
  static GuiIpcMeshInputSwitchRelayPort port;
  return port;
}

} // namespace deskflow::mesh