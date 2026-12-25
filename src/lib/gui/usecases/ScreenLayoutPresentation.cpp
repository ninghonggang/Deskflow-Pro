/*
 * Deskflow-Pro — Pro styling for ServerConfigDialog (screen layout page)
 */

#include "usecases/ScreenLayoutPresentation.h"
#include "usecases/LayoutSyncUseCase.h"

#include "ComputerSetupModel.h"
#include "common/Settings.h"
#include "config/ServerConfig.h"
#include "dialogs/ServerConfigDialog.h"
#include "gui/config/Computer.h"
#include "theme/ProBrandTheme.h"
#include "widgets/ComputerSetupView.h"
#include <QAbstractButton>
#include <QDialog>
#include <QDialogButtonBox>
#include <QGuiApplication>
#include <QPalette>
#include <QLabel>
#include <QPushButton>
#include <QScreen>
#include <QTabWidget>

namespace deskflow::gui::usecases {

void ScreenLayoutPresentation::apply(QDialog &dialog)
{
  dialog.setObjectName(QStringLiteral("ServerConfigDialog"));
  dialog.setMinimumSize(780, 580);
  dialog.resize(qMax(dialog.width(), 780), qMax(dialog.height(), 600));

  theme::ProBrandTheme{}.applyScreenLayout(&dialog);

  if (auto *tabs = dialog.findChild<QTabWidget *>(QStringLiteral("tabWidget"))) {
    tabs->setTabText(0, QObject::tr("组内电脑"));
    tabs->setTabText(1, QObject::tr("热键"));
    tabs->setTabText(2, QObject::tr("高级"));
    tabs->setCurrentIndex(0);
  }

  const bool isClient =
      Settings::value(Settings::Core::CoreMode).value<Settings::CoreMode>() == Settings::CoreMode::Client;
  if (auto *hint = dialog.findChild<QLabel *>(QStringLiteral("label_2"))) {
    hint->setObjectName(QStringLiteral("lblScreenLayoutHint"));
    QString text = QObject::tr(
        "网格只摆放「组内电脑」（MeshComputer：安装 Deskflow 的对等设备），一台一格。\n"
        "扩展屏类型为 DisplayTile：本机附属显示器，仅用于布局预览与虚拟坐标，不参与 mesh 连接与键鼠传输；"
        "打开本页时自动登记为本机别名，不得与对端混在同一行。\n"
        "对端副屏：双击电脑 →「别名」登记（同样不单独占网格格）；不要留空隙、不要对角线只碰一角。"
    );
    if (isClient) {
      text += QObject::tr(
          "\n\n提示：对称 mesh 下仅布局权威可改网格；非权威时此处为只读同步。"
      );
    }
    hint->setText(text);
  }

  if (auto *grid = dialog.findChild<ComputerSetupView *>(QStringLiteral("computerSetupView"))) {
    grid->setObjectName(QStringLiteral("computerSetupView"));
    grid->setMinimumHeight(280);
    grid->setStyleSheet(QStringLiteral(
        "QTableView { background-color: #1E293B; color: #E2E8F0; gridline-color: #334155; "
        "alternate-background-color: #1E293B; selection-background-color: #2563EB; "
        "selection-color: #F8FAFC; }"
    ));
    auto palette = grid->palette();
    palette.setColor(QPalette::Base, QColor(QStringLiteral("#1E293B")));
    palette.setColor(QPalette::Text, QColor(QStringLiteral("#E2E8F0")));
    palette.setColor(QPalette::Highlight, QColor(QStringLiteral("#2563EB")));
    palette.setColor(QPalette::HighlightedText, QColor(QStringLiteral("#F8FAFC")));
    grid->setPalette(palette);
  }

  for (auto *box : dialog.findChildren<QDialogButtonBox *>()) {
    if (auto *save = box->button(QDialogButtonBox::Save)) {
      save->setText(QObject::tr("应用"));
      save->setObjectName(QStringLiteral("btnScreenLayoutApply"));
    }
    if (auto *cancel = box->button(QDialogButtonBox::Cancel)) {
      cancel->setText(QObject::tr("取消"));
    }
    if (auto *reset = box->button(QDialogButtonBox::Reset)) {
      reset->setText(QObject::tr("重置"));
    }
    if (auto *restore = box->button(QDialogButtonBox::RestoreDefaults)) {
      restore->setText(QObject::tr("恢复默认"));
    }
  }
}

void ScreenLayoutPresentation::applyMonitorHints(QDialog &dialog, const ServerConfig &config)
{
  auto *serverDialog = qobject_cast<ServerConfigDialog *>(&dialog);
  if (serverDialog == nullptr) {
    return;
  }

  ComputerSetupModel &model = serverDialog->model();
  model.clearCellSubtitles();

  const QString localName = Settings::value(Settings::Core::ComputerName).toString().trimmed();
  const auto screens = QGuiApplication::screens();
  for (const Computer &computer : config.computers()) {
    if (computer.isNull()) {
      continue;
    }
    QString subtitle;
    if (computer.isServer() && screens.size() > 1) {
      const auto extended = deskflow::gui::usecases::LayoutSyncUseCase::localExtendedDisplayNames(config);
      subtitle = QObject::tr("本机 %1 块显示器（扩展屏为别名，非组内电脑）").arg(screens.size());
      if (!extended.isEmpty()) {
        subtitle += QStringLiteral("\n") + extended.join(QStringLiteral(" · "));
      }
    } else if (!computer.aliases().isEmpty()) {
      subtitle = QObject::tr("含 %1 个别名屏").arg(computer.aliases().size());
    } else if (computer.name() != localName && screens.size() <= 1) {
      subtitle = QObject::tr("双击可添加扩展屏别名");
    }
    if (!subtitle.isEmpty()) {
      model.setCellSubtitle(computer.name(), subtitle);
    }
  }
}

} // namespace deskflow::gui::usecases