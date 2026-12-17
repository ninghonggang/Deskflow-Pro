/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

class QWidget;
class ServerConfig;

namespace deskflow::gui {
class CoreProcess;
}

namespace deskflow::gui::usecases {

class PairingUseCase
{
public:
  static bool open(QWidget *parent, CoreProcess &core, ServerConfig &serverConfig);
};

} // namespace deskflow::gui::usecases