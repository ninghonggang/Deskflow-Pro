/*
 * Deskflow-Pro
 */

#include "usecases/ScreenLayoutUseCase.h"

#include "config/ServerConfig.h"
#include "core/CoreProcess.h"
#include "dialogs/ServerConfigDialog.h"
#include "usecases/LayoutSyncUseCase.h"
#include "usecases/ScreenLayoutPresentation.h"
#include "usecases/SymmetricMeshUseCase.h"

#include "deskflow/mesh/MeshLayoutAuthority.h"

#include <QDialog>
#include <QtGlobal>

namespace deskflow::gui::usecases {

bool ScreenLayoutUseCase::open(QWidget *parent, ServerConfig &config, CoreProcess &core, const QString &message)
{
  if (SymmetricMeshUseCase::isEnabled()) {
    LayoutSyncUseCase::reloadAuthorityLayoutFromSettings(config);
  }
  const bool mayEditGrid =
      !SymmetricMeshUseCase::isEnabled() || deskflow::mesh::isLocalLayoutAuthority();
  if (mayEditGrid) {
    LayoutSyncUseCase::syncLocalExtendedDisplaysToGrid(config);
  }

  ServerConfigDialog dialog(parent, config);
  dialog.setWindowTitle(QObject::tr("屏幕与布局"));
  ScreenLayoutPresentation::apply(dialog);
  ScreenLayoutPresentation::applyMonitorHints(dialog, config);
  if (SymmetricMeshUseCase::isEnabled()) {
    const bool readOnly = !deskflow::mesh::isLocalLayoutAuthority();
    dialog.setScreenGridReadOnly(readOnly);
    const auto syncHint = LayoutSyncUseCase::meshLayoutSyncStatusText();
    if (!syncHint.isEmpty()) {
      dialog.message(syncHint + (message.isEmpty() ? QString() : QStringLiteral("\n\n") + message));
    } else if (!message.isEmpty()) {
      dialog.message(message);
    }
  } else if (!message.isEmpty()) {
    dialog.message(message);
  }
  const auto result = dialog.exec();
  if (result == QDialog::Accepted) {
    if (SymmetricMeshUseCase::isEnabled()) {
      LayoutSyncUseCase::persistAuthorityLayoutFromServerConfig(config);
    }
    if (core.isStarted()) {
      core.restart();
    }
  }
  return result == QDialog::Accepted;
}

} // namespace deskflow::gui::usecases