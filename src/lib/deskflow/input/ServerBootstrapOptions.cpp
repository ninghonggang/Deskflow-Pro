/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/input/ServerBootstrapOptions.h"

#include "common/Settings.h"

namespace deskflow::input {

ServerBootstrapOptions loadServerBootstrapOptions()
{
  ServerBootstrapOptions options;
  options.meshPanicKeyId = static_cast<KeyID>(Settings::value(Settings::Pairing::MeshPanicKeyId).toInt());
  options.meshPanicPressCount = Settings::value(Settings::Pairing::MeshPanicPressCount).toInt();
  options.meshPanicWindowMs = Settings::value(Settings::Pairing::MeshPanicWindowMs).toInt();
  options.coreServicePort = static_cast<quint16>(Settings::value(Settings::Core::Port).toUInt());
  options.switchBlockFullscreen = Settings::value(Settings::Server::SwitchBlockFullscreen).toBool();
  options.switchBlockMaximized = Settings::value(Settings::Server::SwitchBlockMaximized).toBool();
  return options;
}

} // namespace deskflow::input