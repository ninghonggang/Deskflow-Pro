/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "theme/ProBrandTheme.h"

#include <QWidget>

namespace deskflow::gui::theme {

QString ProBrandTheme::stylesheet()
{
  return QStringLiteral(
      "QMainWindow, QDialog { background-color: #F8FAFC; }"
      "QGroupBox { background-color: #FFFFFF; border: 1px solid #E2E8F0; border-radius: 8px; margin-top: 8px; "
      "padding: 8px; }"
      "QGroupBox::title { subcontrol-origin: margin; left: 8px; padding: 0 4px; color: #64748B; }"
      "QPushButton#btnScreenLayout, QPushButton#btnAddDevice, QPushButton#btnProPrimary {"
      "  background-color: #2563EB; color: #FFFFFF; border: none; border-radius: 8px; padding: 6px 14px; }"
      "QPushButton#btnScreenLayout:hover, QPushButton#btnAddDevice:hover, QPushButton#btnProPrimary:hover {"
      "  background-color: #1D4ED8; }"
      "QLabel#lblProConnectionBadge { background-color: #DCFCE7; color: #166534; border-radius: 999px; "
      "padding: 4px 12px; font-weight: 600; }"
      "QLabel#lblProConnectionBadge[state=\"warn\"] { background-color: #FEF3C7; color: #92400E; }"
      "QLabel#lblProConnectionBadge[state=\"error\"] { background-color: #FEE2E2; color: #991B1B; }"
      "QLabel#lblProConnectionBadge[state=\"idle\"] { background-color: #E2E8F0; color: #475569; }"
      "QFrame#frameProTitleBar { background-color: #FFFFFF; border-bottom: 1px solid #E2E8F0; }"
      "QFrame#frameProPanel { background-color: #FFFFFF; border: 1px solid #E2E8F0; border-radius: 10px; }"
      "QFrame#frameProToolbar { background-color: #FFFFFF; border-top: 1px solid #E2E8F0; }"
      "QLabel#lblProPanelTitle { color: #475569; font-size: 12px; font-weight: 700; letter-spacing: 0.04em; }"
      "QLabel#lblProTitleMeta, QLabel#lblProHeaderMeta, QLabel#lblProDiscoveryMeta { color: #64748B; font-size: 12px; }"
      "QLabel#lblProTopologyPrimary { background-color: #EFF6FF; border: 2px solid #2563EB; border-radius: 8px; "
      "padding: 16px 20px; min-width: 100px; }"
      "QLabel#lblProTopologyPeer { background-color: #F1F5F9; border: 2px solid #94A3B8; border-radius: 8px; "
      "padding: 16px 20px; min-width: 100px; color: #334155; }"
      "QFrame#frameProTopologyLink { background-color: #2563EB; border: none; }"
      "QFrame#frameProPeerCard { background-color: #FFFFFF; border: 1px solid #E2E8F0; border-radius: 8px; }"
      "QLabel#lblProPeerName { font-weight: 600; font-size: 13px; }"
      "QLabel#lblProPeerDetail { color: #64748B; font-size: 12px; }"
      "QPushButton#btnProPeerAdd { text-align: left; padding: 10px 12px; border: 1px dashed #CBD5E1; "
      "border-radius: 8px; background-color: #F8FAFC; color: #334155; }"
      "QPushButton#btnProSecondary { padding: 8px 14px; border-radius: 8px; border: 1px solid #CBD5E1; "
      "background-color: #FFFFFF; }"
  );
}

void ProBrandTheme::applyTo(QWidget *root) const
{
  if (!root) {
    return;
  }
  root->setStyleSheet(stylesheet());
}

QString ProBrandTheme::screenLayoutStylesheet()
{
  return QStringLiteral(
      "QDialog#ServerConfigDialog { background-color: #F1F5F9; }"
      "QTabWidget::pane { border: 1px solid #94A3B8; background: #F1F5F9; top: -1px; }"
      "QTabBar::tab { padding: 8px 14px; margin-right: 2px; color: #64748B; }"
      "QTabBar::tab:selected { background: #F1F5F9; color: #0F172A; font-weight: 600; "
      "border: 1px solid #94A3B8; border-bottom: none; border-top-left-radius: 6px; border-top-right-radius: 6px; }"
      "QLabel#lblScreenLayoutHint { color: #475569; font-size: 13px; }"
      "RemoveComputerWidget#lblRemoveComputer, NewComputerWidget#lblNewComputer {"
      "  background: #FFFFFF; border: 2px dashed #94A3B8; border-radius: 8px; min-width: 48px; min-height: 48px; }"
      "ComputerSetupView#computerSetupView {"
      "  background-color: #1E293B; border-radius: 8px; border: 1px solid #334155; }"
      "ComputerSetupView#computerSetupView::item { color: #E2E8F0; }"
      "ComputerSetupView#computerSetupView::item:selected { background-color: rgba(56, 189, 248, 0.25); }"
      "QPushButton#btnScreenLayoutApply { background-color: #2563EB; color: #FFFFFF; border-radius: 6px; "
      "padding: 8px 16px; border: 1px solid #1D4ED8; }"
  );
}

void ProBrandTheme::applyScreenLayout(QWidget *root) const
{
  if (!root) {
    return;
  }
  root->setStyleSheet(stylesheet() + screenLayoutStylesheet());
}

} // namespace deskflow::gui::theme