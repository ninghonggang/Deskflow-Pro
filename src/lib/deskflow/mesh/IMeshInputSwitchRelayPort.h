/*
 * Deskflow-Pro — M-4+ INSW relay to mesh-outbound via GUI IPC
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include <QString>

namespace deskflow::mesh {

class IMeshInputSwitchRelayPort
{
public:
  virtual ~IMeshInputSwitchRelayPort() = default;

  virtual void relaySwitchToRemotePeer(const QString &targetScreenName) = 0;
};

class GuiIpcMeshInputSwitchRelayPort final : public IMeshInputSwitchRelayPort
{
public:
  void relaySwitchToRemotePeer(const QString &targetScreenName) override;
};

[[nodiscard]] IMeshInputSwitchRelayPort &meshInputSwitchRelayPort();

} // namespace deskflow::mesh