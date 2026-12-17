/*
 * Deskflow-Pro
 */

#include "usecases/PairingUseCase.h"

#include "common/Settings.h"
#include "config/ServerConfig.h"
#include "core/CoreProcess.h"
#include "dialogs/PairingWizardDialog.h"
#include "ports/IPairingPort.h"
#include "usecases/SymmetricMeshUseCase.h"

namespace deskflow::gui::usecases {

bool PairingUseCase::open(QWidget *parent, CoreProcess &core, ServerConfig &serverConfig)
{
  deskflow::gui::ports::PairingStrategyPort port;
  PairingWizardDialog dialog(parent, port);
  const auto code = dialog.exec();
  if (code != QDialog::Accepted || !dialog.joinSucceeded()) {
    return false;
  }

  SymmetricMeshUseCase::prepareSymmetricStart(core, serverConfig);
  SymmetricMeshUseCase::applyPrimaryServerMode(core);
  Settings::save();

  if (core.isStarted()) {
    core.restart();
  }
  return true;
}

} // namespace deskflow::gui::usecases