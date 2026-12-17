/*
 * Deskflow-Pro
 */

#include "usecases/PairingUseCase.h"

#include "core/CoreProcess.h"
#include "dialogs/PairingWizardDialog.h"
#include "ports/IPairingPort.h"

#include "common/Settings.h"

namespace deskflow::gui::usecases {

bool PairingUseCase::open(QWidget *parent, CoreProcess &core)
{
  deskflow::gui::ports::PairingStrategyPort port;
  PairingWizardDialog dialog(parent, port);
  const auto code = dialog.exec();
  if (code != QDialog::Accepted || !dialog.joinSucceeded()) {
    return false;
  }

  if (Settings::value(Settings::Core::CoreMode).value<Settings::CoreMode>() == Settings::CoreMode::Client &&
      core.isStarted()) {
    core.restart();
  }
  return true;
}

} // namespace deskflow::gui::usecases