/*
 * Deskflow-Pro — Pro styling for ServerConfigDialog (screen layout page)
 */

#include "usecases/ScreenLayoutPresentation.h"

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
    tabs->setTabText(0, QObject::tr("电脑与显示器"));
    tabs->setTabText(1, QObject::tr("热键"));
    tabs->setTabText(2, QObject::tr("高级"));
    tabs->setCurrentIndex(0);
  }

  const bool isClient =
      Settings::value(Settings::Core::CoreMode).value<Settings::CoreMode>() == Settings::CoreMode::Client;
  if (auto *hint = dialog.findChild<QLabel *>(QStringLiteral("label_2"))) {
    hint->setObjectName(QStringLiteral("lblScreenLayoutHint"));
    QString text = QObject::tr(
        "拖拽显示器方块对齐真实桌面位置；不要留空隙；不要对角线只碰一角。\n"
        "每台物理显示器在网格中占一格：本机扩展屏在权威机打开本页时会尽量自动补齐；"
        "组内另一台电脑的副屏需在该机联网后由布局权威保存一次，或双击电脑用「别名」登记扩展屏名称。"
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
    grid->setMinimumHeight(320);
    grid->setStyleSheet(QStringLiteral(
        "QTableView { background-color: #F8FAFC; color: #0F172A; gridline-color: #94A3B8; "
        "alternate-background-color: #F1F5F9; selection-background-color: #DBEAFE; "
        "selection-color: #0F172A; }"
    ));
  }

  const auto boxes = dialog.findChildren<QDialogButtonBox *>();
  for (auto *box : boxes) {
    if (auto *ok = box->button(QDialogButtonBox::Ok)) {
      ok->setText(QObject::tr("应用"));
      if (auto *btn = qobject_cast<QPushButton *>(ok)) {
        btn->setObjectName(QStringLiteral("btnScreenLayoutApply"));
      }
    }
    if (auto *cancel = box->button(QDialogButtonBox::Cancel)) {
      cancel->setText(QObject::tr("取消"));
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
      subtitle = QObject::tr("本机共 %1 块显示器").arg(screens.size());
      if (QScreen *primary = QGuiApplication::primaryScreen()) {
        subtitle += QStringLiteral("\n%1×%2")
                        .arg(primary->geometry().width())
                        .arg(primary->geometry().height());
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