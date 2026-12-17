/*
 * Deskflow-Pro — Pro styling for ServerConfigDialog (screen layout page)
 */

#include "usecases/ScreenLayoutPresentation.h"

#include "theme/ProBrandTheme.h"
#include "widgets/ComputerSetupView.h"

#include <QAbstractButton>
#include <QDialog>
#include <QDialogButtonBox>
#include <QLabel>
#include <QPushButton>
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

  if (auto *hint = dialog.findChild<QLabel *>(QStringLiteral("label_2"))) {
    hint->setObjectName(QStringLiteral("lblScreenLayoutHint"));
    hint->setText(QObject::tr(
        "拖拽显示器方块对齐真实桌面位置；不要留空隙；不要对角线只碰一角。\n"
        "（与 ShareMouse Monitor Manager / 原有拖拽网格行为一致）"
    ));
  }

  if (auto *grid = dialog.findChild<ComputerSetupView *>(QStringLiteral("computerSetupView"))) {
    grid->setMinimumHeight(320);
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

} // namespace deskflow::gui::usecases