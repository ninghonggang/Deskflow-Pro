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
      "QFrame#frameProDashboard { background-color: #FFFFFF; border: 1px solid #E2E8F0; border-radius: 10px; }"
  );
}

void ProBrandTheme::applyTo(QWidget *root) const
{
  if (!root) {
    return;
  }
  root->setStyleSheet(stylesheet());
}

} // namespace deskflow::gui::theme