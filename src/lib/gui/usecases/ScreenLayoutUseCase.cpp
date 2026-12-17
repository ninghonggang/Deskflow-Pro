/*
 * Deskflow-Pro
 */

#include "usecases/ScreenLayoutUseCase.h"

#include "config/ServerConfig.h"
#include "core/CoreProcess.h"
#include "dialogs/ServerConfigDialog.h"
#include "usecases/ScreenLayoutPresentation.h"

#include <QDialog>
#include <QtGlobal>

namespace deskflow::gui::usecases {

bool ScreenLayoutUseCase::open(QWidget *parent, ServerConfig &config, CoreProcess &core, const QString &message)
{
  ServerConfigDialog dialog(parent, config);
  dialog.setWindowTitle(QObject::tr("屏幕与布局"));
  ScreenLayoutPresentation::apply(dialog);
  if (!message.isEmpty()) {
    dialog.message(message);
  }
  const auto result = dialog.exec();
  if (result == QDialog::Accepted && core.isStarted()) {
    core.restart();
  }
  return result == QDialog::Accepted;
}

} // namespace deskflow::gui::usecases