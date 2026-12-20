/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "ipc/IpcClient.h"

namespace deskflow::gui::ipc {

class MeshOutboundIpcClient final : public IpcClient
{
  Q_OBJECT

public:
  explicit MeshOutboundIpcClient(QObject *parent);

  void sendInputSwitchHint(const QString &targetScreen);
};

} // namespace deskflow::gui::ipc