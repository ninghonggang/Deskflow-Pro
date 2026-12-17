/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include <QDialog>

class QLineEdit;
class QTabWidget;
class QLabel;

namespace deskflow::gui::ports {
class IPairingPort;
}

class PairingWizardDialog : public QDialog
{
  Q_OBJECT

public:
  explicit PairingWizardDialog(QWidget *parent, deskflow::gui::ports::IPairingPort &port);

  [[nodiscard]] bool joinSucceeded() const
  {
    return m_joinSucceeded;
  }

private:
  void refreshHostTab();
  void onCopyKey();
  void onJoin();

  deskflow::gui::ports::IPairingPort &m_port;
  QTabWidget *m_tabs = nullptr;
  QLabel *m_lblScreenName = nullptr;
  QLineEdit *m_editLocalKey = nullptr;
  QLineEdit *m_editPeerName = nullptr;
  QLineEdit *m_editPeerAddress = nullptr;
  QLineEdit *m_editPeerKey = nullptr;
  QLabel *m_lblJoinError = nullptr;
  bool m_joinSucceeded = false;
};