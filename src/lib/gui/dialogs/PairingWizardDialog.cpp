/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "dialogs/PairingWizardDialog.h"

#include "pairing/IPairingStrategy.h"
#include "ports/IPairingPort.h"
#include "theme/UiThemeRegistry.h"

#include <QApplication>
#include <QClipboard>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QTabWidget>
#include <QVBoxLayout>

PairingWizardDialog::PairingWizardDialog(QWidget *parent, deskflow::gui::ports::IPairingPort &port)
    : QDialog(parent),
      m_port(port)
{
  setWindowTitle(tr("添加设备 — 长密钥配对"));
  setMinimumWidth(520);

  m_tabs = new QTabWidget(this);

  auto *hostPage = new QWidget(this);
  auto *hostLayout = new QVBoxLayout(hostPage);
  hostLayout->addWidget(new QLabel(tr("在其他设备上选择「连接到设备」，并填写本机屏幕名与下方密钥。"), hostPage));

  auto *hostForm = new QFormLayout();
  m_lblScreenName = new QLabel(hostPage);
  m_editLocalKey = new QLineEdit(hostPage);
  m_editLocalKey->setReadOnly(true);
  m_editLocalKey->setObjectName(QStringLiteral("editLocalPairingKey"));

  hostForm->addRow(tr("本机屏幕名"), m_lblScreenName);
  hostForm->addRow(tr("安全密钥"), m_editLocalKey);
  hostLayout->addLayout(hostForm);

  auto *copyRow = new QHBoxLayout();
  auto *btnCopy = new QPushButton(tr("复制密钥"), hostPage);
  btnCopy->setObjectName(QStringLiteral("btnProPrimary"));
  connect(btnCopy, &QPushButton::clicked, this, &PairingWizardDialog::onCopyKey);
  copyRow->addWidget(btnCopy);
  copyRow->addStretch();
  hostLayout->addLayout(copyRow);
  hostLayout->addStretch();

  auto *joinPage = new QWidget(this);
  auto *joinLayout = new QVBoxLayout(joinPage);
  joinLayout->addWidget(new QLabel(tr("填写对端屏幕上显示的主机名、地址与密钥（TLS 指纹流程不变）。"), joinPage));

  auto *joinForm = new QFormLayout();
  m_editPeerName = new QLineEdit(joinPage);
  m_editPeerAddress = new QLineEdit(joinPage);
  m_editPeerKey = new QLineEdit(joinPage);
  m_editPeerKey->setEchoMode(QLineEdit::Password);
  joinForm->addRow(tr("对端屏幕名"), m_editPeerName);
  joinForm->addRow(tr("对端地址"), m_editPeerAddress);
  joinForm->addRow(tr("安全密钥"), m_editPeerKey);
  joinLayout->addLayout(joinForm);

  m_lblJoinError = new QLabel(joinPage);
  m_lblJoinError->setStyleSheet(QStringLiteral("color: #B91C1C;"));
  m_lblJoinError->setWordWrap(true);
  m_lblJoinError->hide();
  joinLayout->addWidget(m_lblJoinError);

  auto *btnJoin = new QPushButton(tr("连接"), joinPage);
  btnJoin->setObjectName(QStringLiteral("btnProPrimary"));
  connect(btnJoin, &QPushButton::clicked, this, &PairingWizardDialog::onJoin);
  joinLayout->addWidget(btnJoin, 0, Qt::AlignLeft);
  joinLayout->addStretch();

  m_tabs->addTab(hostPage, tr("本机密钥"));
  m_tabs->addTab(joinPage, tr("连接到设备"));

  auto *buttons = new QDialogButtonBox(QDialogButtonBox::Close, this);
  connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

  auto *root = new QVBoxLayout(this);
  root->addWidget(m_tabs);
  root->addWidget(buttons);
  setLayout(root);

  deskflow::gui::theme::UiThemeRegistry::active().applyTo(this);
  refreshHostTab();
}

void PairingWizardDialog::refreshHostTab()
{
  const auto info = m_port.localInfo();
  m_lblScreenName->setText(info.screenName);
  m_editLocalKey->setText(info.groupKeyDisplay);
}

void PairingWizardDialog::onCopyKey()
{
  if (m_editLocalKey->text().isEmpty()) {
    return;
  }
  QApplication::clipboard()->setText(m_editLocalKey->text());
}

void PairingWizardDialog::onJoin()
{
  m_lblJoinError->hide();
  deskflow::gui::pairing::PairingJoinRequest request;
  request.peerScreenName = m_editPeerName->text();
  request.peerAddress = m_editPeerAddress->text();
  request.pastedKey = m_editPeerKey->text();

  const auto result = m_port.join(request);
  if (!result.ok) {
    m_lblJoinError->setText(result.errorMessage);
    m_lblJoinError->show();
    return;
  }
  m_joinSucceeded = true;
  accept();
}