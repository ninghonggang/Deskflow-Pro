/*
 * Deskflow-Pro — open screen topology editor (ServerConfigDialog)
 */

#pragma once

#include <QString>

class QWidget;

class ServerConfig;

namespace deskflow::gui {
class CoreProcess;
}

namespace deskflow::gui::usecases {

class ScreenLayoutUseCase
{
public:
  /** @return true if user accepted changes */
  static bool open(QWidget *parent, ServerConfig &config, CoreProcess &core, const QString &message = {});
};

} // namespace deskflow::gui::usecases