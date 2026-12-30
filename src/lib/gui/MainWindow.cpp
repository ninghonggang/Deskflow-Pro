/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2025 Deskflow Developers
 * SPDX-FileCopyrightText: (C) 2024 - 2026 Chris Rizzitello <sithord48@gmail.com>
 * SPDX-FileCopyrightText: (C) 2012 - 2024 Synergy App Ltd
 * SPDX-FileCopyrightText: (C) 2008 Volker Lanz <vl@fidra.de>
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "MainWindow.h"
#include "ui_MainWindow.h"

#include "Diagnostic.h"
#include "StyleUtils.h"

#include "dialogs/AboutDialog.h"
#include "dialogs/ClientConfigDialog.h"
#include "dialogs/FingerprintDialog.h"
#include "dialogs/HelpDialog.h"
#include "dialogs/ServerConfigDialog.h"
#include "theme/UiThemeRegistry.h"
#include "usecases/ConnectionDashboardUseCase.h"
#include "usecases/PairingUseCase.h"
#include "usecases/ProConnectionPanelUseCase.h"
#include "usecases/ScreenLayoutUseCase.h"
#include "usecases/LayoutSyncUseCase.h"
#include "usecases/SymmetricMeshUseCase.h"
#include "usecases/MeshPeerRediscoveryUseCase.h"

#include "common/adapters/MeshLayoutNotifyAdapter.h"
#include "common/adapters/SettingsPeerEndpointStore.h"
#include "deskflow/mesh/MeshRuntime.h"

#include "gui/config/Computer.h"

#include <QFrame>
#include <QProcess>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include "dialogs/SettingsDialog.h"

#include "common/ExitCodes.h"
#include "common/PlatformInfo.h"
#include "common/Settings.h"
#include "common/UrlConstants.h"
#include "common/VersionInfo.h"
#include "gui/Messages.h"
#include "gui/TlsUtility.h"
#include "gui/core/CoreProcess.h"
#include "gui/ipc/DaemonIpcClient.h"
#include "gui/widgets/ClipboardProgressDialog.h"
#include "gui/widgets/LogDock.h"
#include "net/FingerprintDatabase.h"
#include "widgets/StatusBar.h"

#include <algorithm>

#include <QCheckBox>
#include <QCloseEvent>
#include <QComboBox>
#include <QDesktopServices>
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QTimer>
#include <QLocalServer>
#include <QLocalSocket>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QNetworkAccessManager>
#include <QNetworkInterface>
#include <QPushButton>
#include <QRegularExpression>
#include <QRegularExpressionValidator>
#include <QScreen>
#include <QScrollBar>
#include <QSignalBlocker>

#include <memory>
#include <QSet>
#include <utility>

#if defined(Q_OS_MACOS)
#include <ApplicationServices/ApplicationServices.h>
#endif

using namespace deskflow::gui;

MainWindow::MainWindow()
    : ui{std::make_unique<Ui::MainWindow>()},
      m_coreProcess(m_serverConfig),
      m_trayIcon{new QSystemTrayIcon(this)},
      m_guiDupeChecker{new QLocalServer(this)},
      m_daemonIpcClient{new ipc::DaemonIpcClient(this)},
      m_logDock{new LogDock(this)},
      m_statusBar{new StatusBar(this)},
      m_clipboardProgress{new ClipboardProgressDialog},
      m_menuFile{new QMenu(this)},
      m_menuEdit{new QMenu(this)},
      m_menuView{new QMenu(this)},
      m_menuHelp{new QMenu(this)},
      m_actionAbout{new QAction(this)},
      m_actionMinimize{new QAction(this)},
      m_actionQuit{new QAction(this)},
      m_actionTrayQuit{new QAction(this)},
      m_actionRestore{new QAction(this)},
      m_actionSettings{new QAction(this)},
      m_actionStartCore{new QAction(this)},
      m_actionRestartCore{new QAction(this)},
      m_actionStopCore{new QAction(this)},
      m_actionShowHelp{new QAction(this)},
      m_networkMonitor{new NetworkMonitor(this)},
      m_meshPeerRediscovery(this)
{
  ui->setupUi(this);

  deskflow::gui::theme::UiThemeRegistry::active().applyTo(this);

  setWindowIcon(QIcon::fromTheme(kRevFqdnName));

  addDockWidget(Qt::BottomDockWidgetArea, m_logDock);

  // Setup Actions
  m_actionAbout->setMenuRole(QAction::AboutRole);
  m_actionAbout->setIcon(QIcon::fromTheme(QIcon::ThemeIcon::HelpAbout));

  m_actionMinimize->setIcon(QIcon::fromTheme(QStringLiteral("window-minimize-pip")));
  m_actionRestore->setIcon(QIcon::fromTheme(QStringLiteral("window-restore-pip")));

  if (!deskflow::platform::isWindows()) {
    m_actionQuit->setShortcut(QKeySequence::Quit);
    m_actionTrayQuit->setShortcut(QKeySequence::Quit);
  }

  m_actionQuit->setIcon(QIcon::fromTheme("application-exit"));
  m_actionQuit->setMenuRole(QAction::QuitRole);

  m_actionTrayQuit->setIcon(QIcon::fromTheme("application-exit"));
  m_actionTrayQuit->setMenuRole(QAction::NoRole);

  m_actionSettings->setIcon(QIcon::fromTheme(QStringLiteral("configure")));
  m_actionSettings->setMenuRole(QAction::PreferencesRole);
  m_actionSettings->setShortcut(QKeySequence::Preferences);

  m_actionStartCore->setIcon(QIcon::fromTheme(QStringLiteral("system-run")));
  m_actionStartCore->setMenuRole(QAction::NoRole);

  m_actionRestartCore->setVisible(false);
  m_actionRestartCore->setIcon(QIcon::fromTheme(QStringLiteral("view-refresh")));
  m_actionRestartCore->setMenuRole(QAction::NoRole);

  m_actionStopCore->setIcon(QIcon::fromTheme(QIcon::ThemeIcon::ProcessStop));
  m_actionStopCore->setMenuRole(QAction::NoRole);

  m_actionShowHelp->setIcon(QIcon::fromTheme(QStringLiteral("question")));
  m_actionShowHelp->setMenuRole(QAction::NoRole);
  m_actionShowHelp->setShortcut(QKeySequence::HelpContents);

  // Setup the Instance Checking
  // In case of a previous crash remove first
  QLocalServer::removeServer(m_guiSocketName);
  m_guiDupeChecker->listen(m_guiSocketName);

  createMenuBar();
  setupControls();
  setupProMainWindow();
  updateText();
  connectSlots();
  setupTrayIcon();
  updateComputerName();
  setHelpFilePath();

  qDebug().noquote() << "active settings path:" << Settings::settingsPath();

  // Force generation of a certificate on the host
  if (TlsUtility::isEnabled()) {
    if (Settings::value(Settings::Security::KeySize).toInt() < 2048) {
      QMessageBox::information(
          this, kAppName,
          tr("Your current TLS key is smaller than the minimum allowed size, A new key 2048-bit key will be generated.")
      );
      Settings::setValue(Settings::Security::KeySize, 2048);
    }
    if (!TlsUtility::isCertValid()) {
      generateCertificate();
    } else {
      m_fingerprint = {QCryptographicHash::Sha256, TlsUtility::certFingerprint()};
    }
  }

  applyConfig();
  m_statusBar->setSecurityIcon(TlsUtility::isEnabled());
  restoreWindow();

#ifdef Q_OS_MACOS
  // Route native quits (Cmd+Q / Apple menu Quit / Dock "Quit") to the usual close-to-tray decision instead.
  installQuitHandler([this] { return !maybeHideToTray(); });
#endif
}
MainWindow::~MainWindow()
{
  // Stop network monitoring
  if (m_networkMonitor) {
    m_networkMonitor->stopMonitoring();
  }

  m_guiDupeChecker->close();
  m_coreProcess.cleanup();

  delete m_clipboardProgress;
  m_clipboardProgress = nullptr;
}

void MainWindow::restoreWindow()
{
  auto windowGeometry = Settings::value(Settings::Gui::WindowGeometry).toRect();
  const auto totalGeometry = QGuiApplication::primaryScreen()->availableGeometry();
  if (!windowGeometry.isValid()) {
    adjustSize();
    windowGeometry = geometry();
  } else {
    setGeometry(windowGeometry);
  }
  m_expandedSize = geometry().size();

  if (!totalGeometry.contains(windowGeometry)) {
    QRect screenGeometry = QGuiApplication::primaryScreen()->geometry();
    move(screenGeometry.center() - rect().center());
  }

  if (!Settings::value(Settings::Gui::LogExpanded).toBool())
    setFixedSize(size());
}

void MainWindow::setupControls()
{
  secureSocket(false);

  ui->btnConfigureServer->setIcon(QIcon::fromTheme(QStringLiteral("configure")));
  ui->btnConfigureClient->setIcon(QIcon::fromTheme(QStringLiteral("configure")));

  if (Settings::value(Settings::Core::LastVersion).toString() != kVersion) {
    Settings::setValue(Settings::Core::LastVersion, kVersion);
  }

  if (!Settings::value(Settings::Gui::LogExpanded).toBool()) {
    m_logDock->hide();
  }

  ui->serverOptions->setVisible(false);
  ui->clientOptions->setVisible(false);

  const auto coreMode = Settings::value(Settings::Core::CoreMode).value<Settings::CoreMode>();
  ui->rbModeClient->setChecked(coreMode == Settings::CoreMode::Client);
  ui->rbModeServer->setChecked(coreMode == Settings::CoreMode::Server);

  ui->lineEditName->setValidator(new QRegularExpressionValidator(m_nameRegEx, this));
  ui->lineEditName->setVisible(false);
  ui->lineEditName->installEventFilter(this);

  if (deskflow::platform::isMac()) {
    ui->rbModeServer->setAttribute(Qt::WA_MacShowFocusRect, false);
    ui->rbModeClient->setAttribute(Qt::WA_MacShowFocusRect, false);
    ui->btnSaveServerConfig->setFixedWidth(ui->btnSaveServerConfig->height());
  } else {
    ui->btnSaveServerConfig->setIconSize(QSize(22, 22));
  }
  setStatusBar(m_statusBar);
}

namespace {

QString meshGridFingerprint(const ServerConfig &config)
{
  QStringList names;
  for (const Computer &computer : std::as_const(config).computers()) {
    if (!computer.isNull()) {
      names.append(computer.name());
    }
  }
  std::ranges::sort(names);
  return names.join(QLatin1Char('|'));
}

} // namespace

void MainWindow::setupProMainWindow()
{
  setWindowTitle(QStringLiteral("Deskflow-Pro"));

  ui->groupBox->setVisible(false);
  ui->widget->setVisible(false);

  m_proShell = new QWidget(ui->topLevelWidget);
  m_proShell->setObjectName(QStringLiteral("frameProShell"));
  auto *shellLayout = new QVBoxLayout(m_proShell);
  shellLayout->setContentsMargins(0, 0, 0, 0);
  shellLayout->setSpacing(0);

  auto *titleBar = new QFrame(m_proShell);
  titleBar->setObjectName(QStringLiteral("frameProTitleBar"));
  auto *titleRow = new QHBoxLayout(titleBar);
  titleRow->setContentsMargins(16, 12, 16, 12);

  auto *lblBrand = new QLabel(QStringLiteral("<b>Deskflow-Pro</b>"), titleBar);
  lblBrand->setTextFormat(Qt::RichText);
  m_lblProTitleMeta = new QLabel(titleBar);
  m_lblProTitleMeta->setObjectName(QStringLiteral("lblProTitleMeta"));
  m_lblProConnectionBadge = new QLabel(tr("Core 未运行"), titleBar);
  m_lblProConnectionBadge->setObjectName(QStringLiteral("lblProConnectionBadge"));
  m_lblProConnectionBadge->setProperty("state", QStringLiteral("idle"));
  m_lblProHeaderMeta = new QLabel(titleBar);
  m_lblProHeaderMeta->setObjectName(QStringLiteral("lblProHeaderMeta"));

  titleRow->addWidget(lblBrand);
  titleRow->addWidget(m_lblProTitleMeta, 1);
  titleRow->addWidget(m_lblProConnectionBadge, 0);
  titleRow->addWidget(m_lblProHeaderMeta, 0);

  auto *body = new QWidget(m_proShell);
  auto *bodyRow = new QHBoxLayout(body);
  bodyRow->setContentsMargins(16, 16, 16, 8);
  bodyRow->setSpacing(16);

  auto *panelTopology = new QFrame(body);
  panelTopology->setObjectName(QStringLiteral("frameProPanel"));
  auto *topoLayout = new QVBoxLayout(panelTopology);
  auto *topoTitle = new QLabel(tr("组内连接拓扑"), panelTopology);
  topoTitle->setObjectName(QStringLiteral("lblProPanelTitle"));
  m_topologyHost = new QWidget(panelTopology);
  m_topologyHost->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
  topoLayout->addWidget(topoTitle);
  topoLayout->addWidget(m_topologyHost, 1);

  auto *panelConnection = new QFrame(body);
  panelConnection->setObjectName(QStringLiteral("frameProPanel"));
  auto *connLayout = new QVBoxLayout(panelConnection);
  auto *connTitle = new QLabel(tr("连接"), panelConnection);
  connTitle->setObjectName(QStringLiteral("lblProPanelTitle"));
  auto *peerScrollHost = new QWidget(panelConnection);
  m_peerListLayout = new QVBoxLayout(peerScrollHost);
  m_peerListLayout->setContentsMargins(0, 0, 0, 0);
  m_lblDiscoveryMeta = new QLabel(panelConnection);
  m_lblDiscoveryMeta->setObjectName(QStringLiteral("lblProDiscoveryMeta"));
  m_btnProPeerAdd = new QPushButton(tr("+ 添加设备\n长密钥配对，组内设备平级加入"), panelConnection);
  m_btnProPeerAdd->setObjectName(QStringLiteral("btnProPeerAdd"));
  connect(m_btnProPeerAdd, &QPushButton::clicked, this, [this] {
    deskflow::gui::usecases::PairingUseCase::open(this, m_coreProcess, m_serverConfig);
  });
  connLayout->addWidget(connTitle);
  connLayout->addWidget(peerScrollHost, 1);
  connLayout->addWidget(m_btnProPeerAdd);
  connLayout->addWidget(m_lblDiscoveryMeta);

  bodyRow->addWidget(panelTopology, 1);
  bodyRow->addWidget(panelConnection, 1);

  auto *toolbar = new QFrame(m_proShell);
  toolbar->setObjectName(QStringLiteral("frameProToolbar"));
  auto *toolRow = new QHBoxLayout(toolbar);
  toolRow->setContentsMargins(16, 10, 16, 10);
  toolRow->setSpacing(8);

  ui->horizontalWidget->layout()->removeWidget(ui->btnToggleCore);
  ui->horizontalWidget->layout()->removeWidget(ui->btnRestartCore);
  toolRow->addWidget(ui->btnToggleCore);
  toolRow->addWidget(ui->btnRestartCore);

  m_btnScreenLayout = new QPushButton(tr("屏幕布局…"), toolbar);
  m_btnScreenLayout->setObjectName(QStringLiteral("btnScreenLayout"));
  connect(m_btnScreenLayout, &QPushButton::clicked, this, [this] {
    deskflow::gui::usecases::ScreenLayoutUseCase::open(this, m_serverConfig, m_coreProcess);
  });

  m_btnAddDevice = new QPushButton(tr("添加设备…"), toolbar);
  m_btnAddDevice->setObjectName(QStringLiteral("btnAddDevice"));
  connect(m_btnAddDevice, &QPushButton::clicked, this, [this] {
    deskflow::gui::usecases::PairingUseCase::open(this, m_coreProcess, m_serverConfig);
  });

  m_btnProSettings = new QPushButton(tr("设置…"), toolbar);
  m_btnProSettings->setObjectName(QStringLiteral("btnProSecondary"));
  connect(m_btnProSettings, &QPushButton::clicked, m_actionSettings, &QAction::trigger);

  m_btnProDiagnostics = new QPushButton(tr("诊断日志"), toolbar);
  m_btnProDiagnostics->setObjectName(QStringLiteral("btnProSecondary"));
  connect(m_btnProDiagnostics, &QPushButton::clicked, this, [this] {
    m_logDock->show();
    m_logDock->raise();
    if (!Settings::value(Settings::Gui::LogExpanded).toBool()) {
      toggleLogVisible(true);
    }
  });

  toolRow->addWidget(m_btnScreenLayout);
  toolRow->addWidget(m_btnAddDevice);
  toolRow->addStretch();
  toolRow->addWidget(m_btnProSettings);
  toolRow->addWidget(m_btnProDiagnostics);

  shellLayout->addWidget(titleBar);
  shellLayout->addWidget(body, 1);
  shellLayout->addWidget(toolbar);

  ui->_2->insertWidget(0, m_proShell);

  m_actMeshListenFallback = new QAction(tr("在组内发布本机屏幕（监听）…"), this);
  connect(m_actMeshListenFallback, &QAction::triggered, this, [this] { ui->rbModeServer->setChecked(true); });
  m_actMeshJoinFallback = new QAction(tr("加入组内对端…"), this);
  connect(m_actMeshJoinFallback, &QAction::triggered, this, [this] { ui->rbModeClient->setChecked(true); });
  auto *actGroupRules = new QAction(tr("组内切换与热键…"), this);
  connect(actGroupRules, &QAction::triggered, this, [this] { showConfigureServer(QString()); });
  m_actMeshConnectFallback = new QAction(tr("连接组内设备…"), this);
  connect(m_actMeshConnectFallback, &QAction::triggered, this, &MainWindow::showConfigureClient);
  m_menuEdit->insertAction(m_actionSettings, m_actMeshJoinFallback);
  m_menuEdit->insertAction(m_actionSettings, m_actMeshListenFallback);
  m_menuEdit->insertSeparator(m_actionSettings);
  m_menuEdit->insertAction(m_actionSettings, m_actMeshConnectFallback);
  m_menuEdit->insertAction(m_actionSettings, actGroupRules);

  setMinimumSize(880, 420);
  if (height() < 440) {
    resize(qMax(width(), 960), 480);
  }
  m_meshGridFingerprint = meshGridFingerprint(m_serverConfig);
  refreshProConnectionUi();
}

QStringList MainWindow::collectTopologyPeerNames(const QString &localScreenName) const
{
  QStringList names;
  QSet<QString> seen;
  const QStringList localGridList = deskflow::gui::usecases::LayoutSyncUseCase::localGridComputerNames(m_serverConfig);
  const QSet<QString> localGridNames(localGridList.begin(), localGridList.end());
  const auto add = [&](const QString &raw) {
    const auto name = raw.trimmed();
    if (name.isEmpty() || name.compare(localScreenName, Qt::CaseInsensitive) == 0) {
      return;
    }
    if (localGridNames.contains(name)) {
      return;
    }
    if (seen.contains(name)) {
      return;
    }
    seen.insert(name);
    names.append(name);
  };

  if (!m_groupPeerNames.isEmpty()) {
    for (const auto &name : m_groupPeerNames) {
      add(name);
    }
    return names;
  }

  if (deskflow::gui::usecases::SymmetricMeshUseCase::isEnabled()) {
    for (const auto &name : deskflow::gui::usecases::LayoutSyncUseCase::authorityMeshComputerNames()) {
      add(name);
    }
    if (!names.isEmpty()) {
      return names;
    }
  }

  // No inbound client: do not mirror the full screen-layout grid (local extended monitors look like extra PCs).
  add(deskflow::common::adapters::peerEndpointStore().snapshot().lastPeerScreenName);

  if (m_coreProcess.mode() == CoreMode::Client) {
    const auto remoteHost = Settings::value(Settings::Client::RemoteHost).toString();
    if (!remoteHost.isEmpty() && names.isEmpty()) {
      add(remoteHost);
    }
  }
  return names;
}

QList<deskflow::gui::usecases::ProPeerRow> MainWindow::buildProPeerRows() const
{
  QList<deskflow::gui::usecases::ProPeerRow> rows;
  const auto proto = Settings::value(Settings::Server::Protocol).toString();

  const auto hostForPeer = [&](const QString &screenName) -> QString {
    if (deskflow::gui::usecases::SymmetricMeshUseCase::isEnabled()) {
      for (const auto &link : deskflow::gui::usecases::SymmetricMeshUseCase::currentPlan().outboundLinks) {
        if (link.peer.screenName.compare(screenName, Qt::CaseInsensitive) == 0 && !link.peer.host.isEmpty()) {
          return link.peer.host.trimmed();
        }
      }
    }
    const auto lastHost = deskflow::common::adapters::peerEndpointStore().snapshot().effectivePeerHost();
    if (!lastHost.isEmpty()) {
      return lastHost;
    }
    return Settings::value(Settings::Client::RemoteHost).toString().trimmed();
  };

  const QStringList peers =
      !m_groupPeerNames.isEmpty() ? m_groupPeerNames : collectTopologyPeerNames(ui->lblComputerName->text());

  for (const auto &name : peers) {
    deskflow::gui::usecases::ProPeerRow row;
    row.screenName = name;
    QStringList parts;
    const QString peerHost = hostForPeer(name);
    if (!peerHost.isEmpty() && !name.contains(QLatin1Char('.'))) {
      parts << peerHost;
    } else if (name.contains(QLatin1Char('.'))) {
      parts << name;
    }
    parts << tr("组内设备");
    if (!proto.isEmpty()) {
      QString protoLabel = proto;
      if (proto.compare(QStringLiteral("barrier"), Qt::CaseInsensitive) == 0) {
        protoLabel = tr("键鼠共享");
      }
      parts << tr("协议 %1").arg(protoLabel);
    }
    row.detailLine = parts.join(QStringLiteral(" · "));
    rows.append(row);
  }
  return rows;
}

deskflow::gui::usecases::ConnectionDashboardViewModel MainWindow::connectionDashboardModel() const
{
  deskflow::gui::usecases::ConnectionDashboardViewModel model;
  model.state = m_coreProcess.connectionState();
  model.coreRunning = m_coreProcess.isStarted();
  model.tlsEnabled = m_secureSocket;
  model.connectedPeerCount = m_groupPeerNames.size();
  const bool meshEnabled = deskflow::gui::usecases::SymmetricMeshUseCase::isEnabled();
  model.symmetricMesh = meshEnabled;
  model.meshOutboundRunning = m_meshOutboundPort.isRunning();
  model.meshOutboundConnected = m_meshOutboundPort.isPeerConnected();
  return model;
}

void MainWindow::refreshProConnectionUi()
{
  if (!m_proShell) {
    return;
  }

  const auto screenName = ui->lblComputerName->text();
  const auto ips = ui->lblIpAddresses->text();
  deskflow::gui::usecases::ProConnectionPanelUseCase::applyTitleMeta(m_lblProTitleMeta, screenName, ips);

  const bool meshEnabled = deskflow::gui::usecases::SymmetricMeshUseCase::isEnabled();
  const bool inboundReady = m_coreProcess.isStarted() &&
                            (m_coreProcess.connectionState() == ConnectionState::Connected ||
                             (m_coreProcess.connectionState() == ConnectionState::Listening &&
                              !m_groupPeerNames.isEmpty()));
  const bool outboundReady =
      m_meshOutboundPort.isPeerConnected() ||
      (meshEnabled && !m_groupPeerNames.isEmpty() && m_meshOutboundPort.isRunning());
  const bool groupConnected =
      meshEnabled ? (inboundReady && outboundReady)
                  : (m_coreProcess.isStarted() && m_coreProcess.connectionState() == ConnectionState::Connected);
  deskflow::gui::usecases::ProConnectionPanelUseCase::applyHeaderMeta(
      m_lblProHeaderMeta, groupConnected, m_secureSocket, m_meshActiveScreen
  );

  const QStringList topologyPeers = collectTopologyPeerNames(screenName);
  const auto model = connectionDashboardModel();
  deskflow::gui::usecases::ConnectionDashboardUseCase::apply(m_lblProConnectionBadge, model);

  deskflow::gui::usecases::ProConnectionPanelUseCase::rebuildTopology(m_topologyHost, screenName, topologyPeers);

  if (m_peerListLayout) {
    deskflow::gui::usecases::ProConnectionPanelUseCase::rebuildPeerList(m_peerListLayout, buildProPeerRows());
  }

  const QString lastHost = [&]() {
    const auto paired = deskflow::common::adapters::peerEndpointStore().snapshot().effectivePeerHost();
    if (!paired.isEmpty()) {
      return paired;
    }
    if (!m_lastDiscoveredHost.isEmpty()) {
      return m_lastDiscoveredHost;
    }
    return Settings::value(Settings::Client::RemoteHost).toString().trimmed();
  }();
  deskflow::gui::usecases::ProConnectionPanelUseCase::applyDiscoveryLine(
      m_lblDiscoveryMeta, lastHost, m_discoveryUiActive, meshEnabled, groupConnected
  );

  if (m_actMeshListenFallback) {
    m_actMeshListenFallback->setVisible(!meshEnabled);
  }
  if (m_actMeshJoinFallback) {
    m_actMeshJoinFallback->setVisible(!meshEnabled);
  }
  if (m_actMeshConnectFallback) {
    m_actMeshConnectFallback->setVisible(!meshEnabled);
  }
}

//////////////////////////////////////////////////////////////////////////////
// Begin slots
//////////////////////////////////////////////////////////////////////////////

// remember: using queued connection allows the render loop to run before
// executing the slot. the default is to instantly call the slot when the
// signal is emitted from the thread that owns the receiver's object.
void MainWindow::connectSlots()
{
  connect(Settings::instance(), &Settings::serverSettingsChanged, this, &MainWindow::serverConfigSaving);
  connect(Settings::instance(), &Settings::settingsChanged, this, &MainWindow::settingsChanged);

  connect(&m_coreProcess, &CoreProcess::error, this, &MainWindow::coreProcessError);
  connect(&m_coreProcess, &CoreProcess::logLine, this, &MainWindow::handleLogLine);
  connect(&m_meshOutbound, &MeshOutboundProcess::logLine, this, &MainWindow::handleLogLine);
  connect(&m_meshPeerRediscovery, &deskflow::gui::usecases::MeshPeerRediscoveryUseCase::refreshFinished, this,
          [this](bool settingsChanged) {
            if (!deskflow::gui::usecases::SymmetricMeshUseCase::isEnabled() || !m_coreProcess.isStarted()) {
              return;
            }
            if (settingsChanged) {
              const auto host = deskflow::common::adapters::peerEndpointStore().snapshot().effectivePeerHost();
              if (!host.isEmpty()) {
                m_lastDiscoveredHost = host;
              }
              deskflow::gui::usecases::SymmetricMeshUseCase::invalidateOutboundLaunchCache();
              if (m_meshOutboundPort.isRunning()) {
                deskflow::gui::usecases::SymmetricMeshUseCase::stopOutbound(m_meshOutboundPort);
              }
              deskflow::gui::usecases::SymmetricMeshUseCase::startOutboundIfNeeded(m_coreProcess, m_meshOutboundPort,
                                                                                   &m_meshPeerRediscovery);
              refreshProConnectionUi();
            } else if (!m_meshOutboundPort.isPeerConnected()) {
              deskflow::gui::usecases::SymmetricMeshUseCase::ensureOutboundRunning(m_coreProcess, m_meshOutboundPort,
                                                                                   &m_meshPeerRediscovery);
            }
          });
  connect(&m_meshOutbound, &MeshOutboundProcess::peerConnectionChanged, this, [this](bool connected) {
    m_coreProcess.syncMeshOutboundPeerState(connected);
    refreshProConnectionUi();
    updateStatus();
    if (!connected && deskflow::gui::usecases::SymmetricMeshUseCase::isEnabled()) {
      QTimer::singleShot(800, this, [this] {
        if (!deskflow::gui::usecases::SymmetricMeshUseCase::isEnabled() || !m_coreProcess.isStarted() ||
            m_meshOutboundPort.isPeerConnected()) {
          return;
        }
        m_meshPeerRediscovery.notifyPeerReachabilityFailed();
        m_meshPeerRediscovery.requestRefresh();
      });
      QTimer::singleShot(12000, this, [this] {
        if (!deskflow::gui::usecases::SymmetricMeshUseCase::isEnabled() || !m_coreProcess.isStarted()) {
          return;
        }
        if (m_meshOutboundPort.isPeerConnected()) {
          return;
        }
        const auto conn = std::make_shared<QMetaObject::Connection>();
        *conn = connect(&m_meshPeerRediscovery,
                        &deskflow::gui::usecases::MeshPeerRediscoveryUseCase::refreshFinished, this,
                        [this, conn](bool settingsChanged) {
                          QObject::disconnect(*conn);
                          if (!deskflow::gui::usecases::SymmetricMeshUseCase::isEnabled() || !m_coreProcess.isStarted() ||
                              m_meshOutboundPort.isPeerConnected()) {
                            return;
                          }
                          if (settingsChanged) {
                            deskflow::gui::usecases::SymmetricMeshUseCase::invalidateOutboundLaunchCache();
                            if (m_meshOutboundPort.isRunning()) {
                              deskflow::gui::usecases::SymmetricMeshUseCase::stopOutbound(m_meshOutboundPort);
                            }
                            deskflow::gui::usecases::SymmetricMeshUseCase::startOutboundIfNeeded(
                                m_coreProcess, m_meshOutboundPort, &m_meshPeerRediscovery);
                          } else {
                            deskflow::gui::usecases::SymmetricMeshUseCase::ensureOutboundRunning(
                                m_coreProcess, m_meshOutboundPort, &m_meshPeerRediscovery);
                          }
                        });
        m_meshPeerRediscovery.requestRefresh();
      });
    }
  });
  connect(&m_meshOutbound, &MeshOutboundProcess::processEnded, this, [this](int exitCode) {
    // Unix: deskflow-core terminated via QProcess::terminate() → exit code 15 (SIGTERM).
    if (exitCode == 15) {
      qDebug("mesh outbound: intentional stop (SIGTERM), not scheduling auto-restart");
      return;
    }
    if (exitCode == s_exitDuplicate) {
      qDebug("mesh outbound: duplicate instance (lock held elsewhere), not scheduling auto-restart");
      return;
    }
    qInfo("mesh outbound: scheduling restart after exit %d", exitCode);
    QTimer::singleShot(3000, this, [this] {
      deskflow::gui::usecases::SymmetricMeshUseCase::invalidateOutboundLaunchCache();
      deskflow::gui::usecases::SymmetricMeshUseCase::ensureOutboundRunning(m_coreProcess, m_meshOutboundPort,
                                                                           &m_meshPeerRediscovery);
    });
  });
  auto *meshOutboundMaintain = new QTimer(this);
  meshOutboundMaintain->setInterval(10000);
  connect(meshOutboundMaintain, &QTimer::timeout, this, [this] {
    if (!deskflow::gui::usecases::SymmetricMeshUseCase::isEnabled() || !m_coreProcess.isStarted()) {
      return;
    }
    // ROAM while outbound TLS is up causes refreshFinished churn and intentional SIGTERM (exit 15).
    if (m_meshOutboundPort.isPeerConnected()) {
      return;
    }
    m_meshPeerRediscovery.requestRefresh();
  });
  meshOutboundMaintain->start();
  auto *meshTcpEstablishedProbe = new QTimer(this);
  meshTcpEstablishedProbe->setInterval(5000);
  connect(meshTcpEstablishedProbe, &QTimer::timeout, this, [this] {
    if (!deskflow::gui::usecases::SymmetricMeshUseCase::isEnabled() || !m_meshOutboundPort.isRunning() ||
        m_meshOutboundPort.isPeerConnected()) {
      return;
    }
    const QString peerHost = deskflow::common::adapters::peerEndpointStore().snapshot().effectivePeerHost();
    if (peerHost.isEmpty()) {
      return;
    }
    auto *lsof = new QProcess(this);
    lsof->setProgram(QStringLiteral("/usr/sbin/lsof"));
    lsof->setArguments({QStringLiteral("-nP"), QStringLiteral("-iTCP:24800"),
                        QStringLiteral("-sTCP:ESTABLISHED")});
    connect(lsof, &QProcess::finished, this, [this, lsof, peerHost](int, QProcess::ExitStatus) {
      const QString peers = QString::fromUtf8(lsof->readAllStandardOutput());
      if (peers.contains(QStringLiteral("->") + peerHost + QStringLiteral(":24800"))) {
        m_meshOutboundPort.notePeerLinkEstablished();
        m_coreProcess.syncMeshOutboundPeerState(true);
      }
      lsof->deleteLater();
    });
    lsof->start();
  });
  meshTcpEstablishedProbe->start();
  connect(&m_coreProcess, &CoreProcess::coreIpcConnected, this, [this] {
    m_coreProcess.syncMeshOutboundPeerState(m_meshOutboundPort.isPeerConnected());
  });
  connect(&m_coreProcess, &CoreProcess::activeComputerChanged, this, [this](const QString &name) {
    m_meshActiveScreen = name;
    deskflow::mesh::runtimeInputRouter().onActiveScreenChanged(name);
    refreshProConnectionUi();
  });
  connect(&m_coreProcess, &CoreProcess::meshPanicRequested, this, [this](const QString &mode) {
    if (mode == QStringLiteral("disconnect")) {
      deskflow::gui::usecases::SymmetricMeshUseCase::stopOutbound(m_meshOutboundPort);
    }
  });
  connect(&m_coreProcess, &CoreProcess::meshAuthorityLayoutChanged, this, [this](const QString &args) {
    const int sep = args.indexOf(QLatin1Char('|'));
    if (sep > 0) {
      const QString json = args.mid(sep + 1);
      if (deskflow::gui::usecases::LayoutSyncUseCase::applyAuthorityLayoutJson(m_serverConfig, json)) {
        m_serverConfig.commit();
        Settings::save();
        serverConfigSaving();
      }
    }
  });
  m_meshLayoutWatcher = new QFileSystemWatcher(this);
  const auto stampPath = deskflow::common::adapters::meshLayoutNotifyStampPath();
  if (QFile::exists(stampPath)) {
    m_meshLayoutWatcher->addPath(stampPath);
  } else {
    QFile stub(stampPath);
    if (stub.open(QIODevice::WriteOnly)) {
      stub.write("0");
      stub.close();
    }
    m_meshLayoutWatcher->addPath(stampPath);
  }
  auto *meshLayoutNotifyDebounce = new QTimer(this);
  meshLayoutNotifyDebounce->setSingleShot(true);
  meshLayoutNotifyDebounce->setInterval(1000);
  connect(meshLayoutNotifyDebounce, &QTimer::timeout, this, &MainWindow::applyMeshAuthorityLayoutNotify);
  connect(m_meshLayoutWatcher, &QFileSystemWatcher::fileChanged, this,
          [this, meshLayoutNotifyDebounce](const QString &path) {
            Q_UNUSED(path);
            meshLayoutNotifyDebounce->start();
            if (m_meshLayoutWatcher && !m_meshLayoutWatcher->files().contains(deskflow::common::adapters::meshLayoutNotifyStampPath())) {
              m_meshLayoutWatcher->addPath(deskflow::common::adapters::meshLayoutNotifyStampPath());
            }
          });
  connect(
      &m_coreProcess, &CoreProcess::processStateChanged, this, &MainWindow::coreProcessStateChanged,
      Qt::QueuedConnection
  );
  connect(&m_coreProcess, &CoreProcess::connectionStateChanged, this, &MainWindow::coreConnectionStateChanged);
  connect(&m_coreProcess, &CoreProcess::coreIpcConnected, this, [this] {
    if (m_coreProcess.mode() == CoreMode::Server && m_coreProcess.isStarted()) {
      const auto conn = std::make_shared<QMetaObject::Connection>();
      *conn = connect(&m_meshPeerRediscovery,
                      &deskflow::gui::usecases::MeshPeerRediscoveryUseCase::refreshFinished, this,
                      [this, conn](bool /*settingsChanged*/) {
                        QObject::disconnect(*conn);
                        if (!m_meshOutboundPort.isRunning()) {
                          deskflow::gui::usecases::SymmetricMeshUseCase::invalidateOutboundLaunchCache();
                        }
                        deskflow::gui::usecases::SymmetricMeshUseCase::startOutboundIfNeeded(
                            m_coreProcess, m_meshOutboundPort, &m_meshPeerRediscovery);
                      });
      m_meshPeerRediscovery.requestRefresh();
    }
  });
  connect(&m_coreProcess, &CoreProcess::peerAnnounceReceived, this, &MainWindow::onMeshPeerEndpointFromCore);
  connect(&m_coreProcess, &CoreProcess::meshPeerEndpointReceived, this, &MainWindow::onMeshPeerEndpointFromCore);
  connect(&m_coreProcess, &CoreProcess::secureSocket, this, &MainWindow::secureSocket);
  connect(
      &m_coreProcess, &CoreProcess::daemonIpcClientConnectionFailed, this, &MainWindow::daemonIpcClientConnectionFailed
  );
  connect(&m_coreProcess, &CoreProcess::securityLevelChanged, m_statusBar, &StatusBar::setSecurityLevel);
  connect(&m_coreProcess, &CoreProcess::clipboardSending, m_statusBar, &StatusBar::showClipboardSending);
  // The transfers are shown in one window with progress bars instead of a tray
  // balloon per chunk: a 12 MB copy reports 192 chunks, and the queued
  // balloons kept reporting progress minutes after the transfer had finished.
  // File clipboard: no UI on copy/metadata (clipboard_lazy_transfer.md §2). Progress
  // starts on clipboardSending / clipboardReceiving when bytes actually move.
  connect(&m_coreProcess, &CoreProcess::clipboardPreparing, this, [](const QString &) {});
  connect(&m_coreProcess, &CoreProcess::clipboardPreparingCancelled, this, [this] {
    m_clipboardProgress->cancelPreparing();
  });
  connect(&m_coreProcess, &CoreProcess::clipboardSending, this, [this](qint64 bytes, const QString &peer) {
    m_clipboardProgress->startTransfer(QStringLiteral("sending"), bytes, peer);
  });
  connect(&m_coreProcess, &CoreProcess::clipboardReceiving, this, [this](qint64 bytes, const QString &peer) {
    m_clipboardProgress->startTransfer(QStringLiteral("receiving"), bytes, peer);
  });
  connect(
      &m_coreProcess, &CoreProcess::clipboardProgress, m_clipboardProgress, &ClipboardProgressDialog::updateTransfer
  );
  connect(&m_coreProcess, &CoreProcess::clipboardSent, this, [this](const QString &peer) {
    m_clipboardProgress->finishTransfer(QStringLiteral("sending"), peer);
  });
  connect(&m_coreProcess, &CoreProcess::clipboardReceived, this, [this](const QString &peer) {
    m_clipboardProgress->finishTransfer(QStringLiteral("receiving"), peer);
  });
  connect(m_statusBar, &StatusBar::requestShowClipboardProgress, this, [this] {
    m_clipboardProgress->showAgain();
  });
  connect(&m_coreProcess, &CoreProcess::clipboardSent, m_statusBar, &StatusBar::showClipboardSent);
  connect(&m_coreProcess, &CoreProcess::clipboardReceived, m_statusBar, &StatusBar::showClipboardReceived);
  connect(&m_coreProcess, &CoreProcess::clipboardOverLimit, m_statusBar, &StatusBar::showClipboardOverLimit);
  connect(
      &m_coreProcess, &CoreProcess::clipboardFailed, this,
      [this](const QString &peer, const QString &direction, const QString &reason) {
        if (reason == QStringLiteral("cancelled")) {
          m_clipboardProgress->cancelTransfer(direction);
        } else {
          m_clipboardProgress->failTransfer(direction, peer, reason);
        }
      }
  );
  connect(&m_coreProcess, &CoreProcess::clipboardFailed, m_statusBar, &StatusBar::showClipboardFailed);
  connect(m_clipboardProgress, &ClipboardProgressDialog::cancelRequested, &m_coreProcess, &CoreProcess::cancelClipboardTransfer);

  connect(m_actionAbout, &QAction::triggered, this, &MainWindow::openAboutDialog);
  connect(m_actionMinimize, &QAction::triggered, this, &MainWindow::hide);

  connect(m_actionQuit, &QAction::triggered, this, &MainWindow::close);
  connect(m_actionTrayQuit, &QAction::triggered, this, &MainWindow::close);
  connect(m_actionRestore, &QAction::triggered, this, &MainWindow::showAndActivate);
  connect(m_actionSettings, &QAction::triggered, this, &MainWindow::openSettings);
  connect(m_actionStartCore, &QAction::triggered, this, &MainWindow::startCore);
  connect(m_actionRestartCore, &QAction::triggered, this, &MainWindow::resetCore);
  connect(m_actionStopCore, &QAction::triggered, this, &MainWindow::stopCore);
  connect(m_actionShowHelp, &QAction::triggered, this, &MainWindow::showHelpViewer);

  // Mac os tray will only show a menu
  if (!deskflow::platform::isMac())
    connect(m_trayIcon, &QSystemTrayIcon::activated, this, &MainWindow::trayIconActivated);

  connect(&m_coreProcess, &CoreProcess::connectedClientsChanged, this, &MainWindow::serverClientsChanged);
  connect(&m_coreProcess, &CoreProcess::unrecognisedClient, this, &MainWindow::handleUnrecognisedClient);
  connect(&m_coreProcess, &CoreProcess::connectionRefused, this, &MainWindow::handleConnectionRefused);
  connect(&m_coreProcess, &CoreProcess::retryIn, this, &MainWindow::updateTimeoutDelay);
  connect(&m_coreProcess, &CoreProcess::serverDiscoveryStatus, this, &MainWindow::serverDiscoveryStatus);
  connect(&m_coreProcess, &CoreProcess::peerFingerprint, this, &MainWindow::handlePeerFingerprint);
  connect(&m_coreProcess, &CoreProcess::missingKeyboardLayouts, this, &MainWindow::handleMissingKeyboardLayouts);

  connect(ui->btnToggleCore, &QPushButton::clicked, m_actionStartCore, &QAction::trigger, Qt::UniqueConnection);

  connect(ui->btnRestartCore, &QPushButton::clicked, this, &MainWindow::resetCore);

  connect(ui->cbHostname->lineEdit(), &QLineEdit::returnPressed, ui->btnToggleCore, &QPushButton::click);
  connect(ui->cbHostname, &QComboBox::editTextChanged, this, &MainWindow::remoteHostChanged);

  connect(ui->btnSaveServerConfig, &QPushButton::clicked, this, &MainWindow::saveServerConfig);
  connect(ui->btnConfigureServer, &QPushButton::clicked, this, [this] { showConfigureServer(""); });
  connect(ui->btnConfigureClient, &QPushButton::clicked, this, [this] { showConfigureClient(); });
  connect(ui->lblComputerName, &QLabel::linkActivated, this, &MainWindow::openSettings);

  connect(ui->rbModeServer, &QRadioButton::toggled, this, &MainWindow::coreModeToggled);
  connect(ui->rbModeClient, &QRadioButton::toggled, this, &MainWindow::coreModeToggled);

  connect(m_logDock->toggleViewAction(), &QAction::toggled, this, &MainWindow::toggleLogVisible);

  connect(m_statusBar, &StatusBar::requestShowMyFingerprints, this, &MainWindow::showMyFingerprint);
  connect(m_statusBar, &StatusBar::requestUpdateVersion, this, &MainWindow::openGetNewVersionUrl);
  connect(&m_versionChecker, &VersionChecker::updateFound, m_statusBar, &StatusBar::updateFound);

  connect(m_guiDupeChecker, &QLocalServer::newConnection, this, &MainWindow::showAndActivate);

  connect(ui->btnEditName, &QPushButton::clicked, this, &MainWindow::showHostNameEditor);

  connect(ui->lineEditName, &QLineEdit::editingFinished, this, &MainWindow::setHostName);

  connect(m_networkMonitor, &NetworkMonitor::ipAddressesChanged, this, &MainWindow::updateIpLabel);
}

void MainWindow::toggleLogVisible(bool visible)
{
  // When the main window is hidden e.g. close to tray / minimized), this also triggers the log visibility toggle,
  // but we don't want to hide the log in this case since we would need to un-hide it when the window is shown again.
  if (!isVisible() || isMinimized()) {
    qDebug() << "not toggling log, window not visible";
    return;
  }

  setFixedSize(16777215, 16777215);
  Settings::setValue(Settings::Gui::LogExpanded, visible);
  if (visible) {
    if (m_logDock->isFloating()) {
      adjustSize();
      setFixedSize(size());
    } else {
      QTimer::singleShot(15, this, [&] { resize(m_expandedSize); });
    }
  } else {
    if (!m_logDock->isFloating()) {
      m_expandedSize = geometry().size();
    }
    m_logDock->hide();
    if (!m_logDock->isFloating()) {
      adjustSize();
    }
    setFixedSize(size());
  }
  Settings::setValue(Settings::Gui::WindowGeometry, geometry());
}

void MainWindow::settingsChanged(const QString &key)
{
  if (key == Settings::Log::Level) {
    m_coreProcess.applyLogLevel();
    return;
  }

  if (key == Settings::Core::ComputerName)
    updateComputerName();

  if ((key == Settings::Security::Certificate) || (key == Settings::Security::KeySize) ||
      (key == Settings::Security::TlsEnabled) || (key == Settings::Security::CheckPeers)) {
    if (TlsUtility::isEnabled()) {
      if (!TlsUtility::isCertValid()) {
        qWarning() << tr("invalid certificate, generating a new one");
        TlsUtility::generateCertificate();
      }
      m_fingerprint = {QCryptographicHash::Sha256, TlsUtility::certFingerprint()};
      updateFingerprintButton();
    }
    updateSecurityIcon(m_statusBar->securityIconVisible());
    return;
  }
}

void MainWindow::serverConfigSaving()
{
  const QString gridFp = meshGridFingerprint(m_serverConfig);
  const bool gridChanged = gridFp != m_meshGridFingerprint;
  m_serverConfig.commit();
  refreshProConnectionUi();
  if (!deskflow::gui::usecases::SymmetricMeshUseCase::isEnabled() || !m_coreProcess.isStarted()) {
    return;
  }
  if (!gridChanged) {
    return;
  }
  m_meshGridFingerprint = gridFp;
  m_coreProcess.restart();
}

void MainWindow::applyMeshAuthorityLayoutNotify()
{
  if (!deskflow::gui::usecases::SymmetricMeshUseCase::isEnabled()) {
    return;
  }
  if (deskflow::gui::usecases::LayoutSyncUseCase::reloadAuthorityLayoutFromSettings(m_serverConfig)) {
    m_serverConfig.commit();
    Settings::save();
    serverConfigSaving();
  }
}

void MainWindow::trayIconActivated(QSystemTrayIcon::ActivationReason reason)
{
  if (reason != QSystemTrayIcon::Trigger)
    return;
  isVisible() ? hide() : showAndActivate();
}

void MainWindow::coreProcessError(CoreProcess::Error error)
{
  if (error == CoreProcess::Error::AddressMissing) {
    QMessageBox::warning(
        this, tr("Address missing"), tr("Please enter the hostname or IP address of the other computer.")
    );
  } else if (error == CoreProcess::Error::StartFailed) {
    show();
    auto message = tr("The Core executable could not be started.\n"
                      "Please check if you have sufficient permissions to run %1.")
                       .arg(kCoreBinName);

    if (Settings::value(Settings::Core::CoreMode) == Settings::CoreMode::Server) {
      const auto mode =
          Settings::value(Settings::Server::ExternalConfigFile).toBool() ? tr("read") : tr("read and write");
      message.append(tr("\nAdditionally, check you are able to %1 the server config file: %2")
                         .arg(mode, Settings::serverConfigFile()));
    }
    QMessageBox::warning(this, kAppName, message);
  }
}

void MainWindow::startCore()
{
  deskflow::gui::usecases::SymmetricMeshUseCase::invalidateOutboundLaunchCache();
  deskflow::gui::usecases::SymmetricMeshUseCase::prepareSymmetricStart(m_coreProcess, m_serverConfig);
  applyMeshAuthorityLayoutNotify();
  if (deskflow::gui::usecases::SymmetricMeshUseCase::isEnabled()) {
    QSignalBlocker serverBlocker(ui->rbModeServer);
    QSignalBlocker clientBlocker(ui->rbModeClient);
    ui->rbModeServer->setChecked(true);
    ui->rbModeClient->setChecked(false);
    m_coreProcess.setMode(CoreMode::Server);
    Settings::setValue(Settings::Core::CoreMode, Settings::CoreMode::Server);
  }

  // No Mode Set
  if (m_coreProcess.mode() == CoreMode::None) {
    qDebug().noquote() << "skipping core start, no mode set";
    return;
  }

  // Invalid client settings. An empty address is fine when automatic
  // discovery is enabled: the core finds the server on the local network.
  const bool autoDiscovery = Settings::value(Settings::Client::AutoServerDiscovery).toBool();
  if (m_coreProcess.mode() == CoreMode::Client && !autoDiscovery &&
      Settings::value(Settings::Client::RemoteHost).toString().isEmpty()) {
    qDebug().noquote() << "skipping core start, undefined remotehost";
    return;
  }

  // Save current IP state when server starts
  if (m_coreProcess.mode() == CoreMode::Server && Settings::value(Settings::Core::Interface).toString().isEmpty()) {
    m_serverStartIPs = NetworkMonitor::validAddresses();
    m_serverStartSuggestedIP = m_serverStartIPs.isEmpty() ? "" : m_serverStartIPs.first();
  }

  m_actionStartCore->setVisible(false);
  m_actionRestartCore->setVisible(true);
  m_coreProcess.start();
}

void MainWindow::stopCore()
{
  qDebug() << "stopping core process";
  deskflow::gui::usecases::SymmetricMeshUseCase::stopOutbound(m_meshOutboundPort);
  m_coreProcess.stop();
  m_actionStartCore->setVisible(true);
  m_actionRestartCore->setVisible(false);
}

void MainWindow::clearSettings()
{
  qDebug() << "clearing settings";

  m_networkMonitor->stopMonitoring();

  disconnect(&m_coreProcess, nullptr, this, nullptr);
  disconnect(&m_versionChecker, nullptr, this, nullptr);
  disconnect(m_guiDupeChecker, nullptr, this, nullptr);
  disconnect(m_trayIcon, nullptr, this, nullptr);
  disconnect(m_logDock->toggleViewAction(), nullptr, this, nullptr);

  m_coreProcess.stop();
  m_coreProcess.clearSettings();

  m_saveOnExit = false;
  diagnostic::clearSettings(true);
}

bool MainWindow::saveServerConfig()
{
  QString fileName = QFileDialog::getSaveFileName(this, tr("Save server configuration as..."));

  if (!fileName.isEmpty() && !m_serverConfig.save(fileName)) {
    QMessageBox::warning(this, tr("Save failed"), tr("Could not save server configuration to file."));
    return true;
  }

  return false;
}

void MainWindow::openAboutDialog()
{
  AboutDialog about(this);
  about.exec();
}

void MainWindow::openGetNewVersionUrl() const
{
  QDesktopServices::openUrl(QUrl(kUrlDownload));
}

void MainWindow::openSettings()
{
  auto dialog = SettingsDialog(this, m_serverConfig);

  connect(&dialog, &SettingsDialog::requestRemoveAllSettings, this, &MainWindow::clearSettings, Qt::UniqueConnection);
  if (dialog.exec() == QDialog::Accepted) {
    Settings::save();
    disconnect(&dialog, &SettingsDialog::requestRemoveAllSettings, nullptr, nullptr);

    applyConfig();

    if (m_coreProcess.isStarted()) {
      m_coreProcess.restart();
    }
  }
}

void MainWindow::resetCore()
{
  m_coreProcess.restart();
}

void MainWindow::showMyFingerprint()
{
  FingerprintDialog fingerprintDialog(this, m_fingerprint);
  fingerprintDialog.exec();
}

void MainWindow::coreModeToggled(bool checked)
{
  // this method is called when rbClient or rbServer toggles
  // with both being in the same group one must be turned on if the other is turned off
  // only react to toggle on to avoid calling everything twice when the user switches modes
  if (!checked)
    return;

  Settings::CoreMode mode = Settings::CoreMode::None;

  if (ui->rbModeServer->isChecked())
    mode = Settings::CoreMode::Server;
  if (ui->rbModeClient->isChecked())
    mode = Settings::CoreMode::Client;

  qDebug() << QStringLiteral("change mode to: %1").arg(QVariant::fromValue(mode).toString());

  if (m_coreProcess.isStarted() && m_coreProcess.mode() != mode)
    m_coreProcess.stop();
  m_coreProcess.setMode(mode);

  Settings::setValue(Settings::Core::CoreMode, mode);
  Settings::save();

  updateModeControls();
}

void MainWindow::updateModeControls()
{
  const auto mode = m_coreProcess.mode();
  const bool isServer = mode == Settings::CoreMode::Server;
  const bool isClient = mode == Settings::CoreMode::Client;

  ui->serverOptions->setVisible(isServer);
  ui->clientOptions->setVisible(isClient);
  ui->lblNoMode->setVisible(!isServer && !isClient);
  toggleCanRunCore(canRunCore());

  ui->lblIpAddresses->setVisible(
      (isClient && !Settings::value(Settings::Core::Interface).toString().isEmpty()) || isServer
  );

  if (ui->lblIpAddresses->isVisible())
    updateNetworkInfo();

  if (isServer) {
    m_networkMonitor->startMonitoring();
  } else {
    m_networkMonitor->stopMonitoring();
  }

  if (isServer || isClient)
    updateModeControlLabels();
}

void MainWindow::updateModeControlLabels()
{
  const bool isServer = m_coreProcess.mode() == CoreMode::Server;
  const bool isStarted = m_coreProcess.isStarted();

  QString startText;
  QString stopText;
  QIcon startIcon;
  QIcon stopIcon;

  if (isServer) {
    startText = tr("Start");
    stopText = tr("Stop");
    startIcon = QIcon::fromTheme(QStringLiteral("system-run"));
    stopIcon = QIcon::fromTheme(QIcon::ThemeIcon::ProcessStop);
  } else {
    startText = tr("Connect");
    stopText = tr("Disconnect");
    startIcon = QIcon::fromTheme(QStringLiteral("network-connect"));
    stopIcon = QIcon::fromTheme(QStringLiteral("network-disconnect"));
  }

  m_actionStartCore->setText(startText);
  m_actionStartCore->setIcon(startIcon);
  m_actionStopCore->setText(stopText);
  m_actionStopCore->setIcon(stopIcon);

  if (isStarted) {
    ui->btnToggleCore->setText(stopText);
    ui->btnToggleCore->setIcon(stopIcon);
  } else {
    ui->btnToggleCore->setText(startText);
    ui->btnToggleCore->setIcon(startIcon);
  }
}

void MainWindow::updateSecurityIcon(bool visible)
{
  m_statusBar->setSecurityIconVisible(visible);
  if (!visible)
    return;
  m_statusBar->setSecurityIcon(TlsUtility::isEnabled());
}

void MainWindow::updateNetworkInfo()
{
  const auto mode = m_coreProcess.mode();
  if (mode == CoreMode::None) {
    return;
  }

  if (mode == CoreMode::Server)
    updateIpLabel(NetworkMonitor::validAddresses());
  else
    updateIpLabel({Settings::value(Settings::Core::Interface).toString()});
}

void MainWindow::serverConnectionConfigureClient(const QString &clientName)
{
  m_serverConfigDialogVisible = true;
  ServerConfigDialog dialog(this, m_serverConfig);
  if (dialog.addClient(clientName) && dialog.exec() == QDialog::Accepted) {
    m_coreProcess.restart();
  }
  m_serverConfigDialogVisible = false;
}

//////////////////////////////////////////////////////////////////////////////
// End slots
//////////////////////////////////////////////////////////////////////////////

void MainWindow::open()
{
  if (!Settings::value(Settings::Gui::Autohide).toBool())
    showAndActivate();
  else if (deskflow::platform::isMac())
    // macOS to call hide after this function ends
    QTimer::singleShot(1, this, &MainWindow::hide);
  else
    hide();

  // if a critical error was shown just before the main window (i.e. on app
  // load), it will be hidden behind the main window. therefore we need to raise
  // it up in front of the main window.
  // HACK: because the `onShown` event happens just as the window is shown, the
  // message box has a chance of being raised under the main window. to solve
  // this we delay the error dialog raise by a split second. this seems a bit
  // hacky and fragile, so maybe there's a better approach.
  const auto kCriticalDialogDelay = 100;
  QTimer::singleShot(kCriticalDialogDelay, this, &messages::raiseCriticalDialog);

  if (!Settings::value(Settings::Gui::AutoUpdateCheck).isValid()) {
    Settings::setValue(Settings::Gui::AutoUpdateCheck, messages::showUpdateCheckOption(this));
  }

  if (Settings::value(Settings::Gui::AutoUpdateCheck).toBool()) {
    m_versionChecker.checkLatest();
  } else {
    qDebug() << "skipping check for new version, disabled";
  }

  if (deskflow::gui::usecases::SymmetricMeshUseCase::isEnabled() &&
      m_coreProcess.mode() == Settings::CoreMode::Client) {
    deskflow::gui::usecases::SymmetricMeshUseCase::prepareSymmetricStart(m_coreProcess, m_serverConfig);
    applyMeshAuthorityLayoutNotify();
    QSignalBlocker serverBlocker(ui->rbModeServer);
    QSignalBlocker clientBlocker(ui->rbModeClient);
    ui->rbModeServer->setChecked(true);
    ui->rbModeClient->setChecked(false);
    m_coreProcess.setMode(Settings::CoreMode::Server);
    Settings::setValue(Settings::Core::CoreMode, Settings::CoreMode::Server);
    if (m_coreProcess.isStarted()) {
      m_coreProcess.restart();
    }
  }

  if (Settings::value(Settings::Gui::AutoStartCore).toBool()) {
    startCore();
  }

}

void MainWindow::createMenuBar()
{
  m_menuFile->addAction(m_actionStartCore);
  m_menuFile->addAction(m_actionRestartCore);
  m_menuFile->addAction(m_actionStopCore);
  m_menuFile->addSeparator();
  m_menuFile->addAction(m_actionQuit);

  m_menuEdit->addAction(m_actionSettings);

  m_menuView->addAction(m_logDock->toggleViewAction());

  m_menuHelp->addAction(m_actionAbout);
  m_menuHelp->addAction(m_actionShowHelp);

  auto menuBar = new QMenuBar(this);
  menuBar->addMenu(m_menuFile);
  menuBar->addMenu(m_menuEdit);
  menuBar->addMenu(m_menuView);
  menuBar->addMenu(m_menuHelp);

  setMenuBar(menuBar);
}

void MainWindow::setupTrayIcon()
{
  auto trayMenu = new QMenu(this);
  trayMenu->addActions(
      {m_actionStartCore, m_actionRestartCore, m_actionStopCore, m_actionMinimize, m_actionRestore, m_actionTrayQuit}
  );
  trayMenu->insertSeparator(m_actionMinimize);
  trayMenu->insertSeparator(m_actionTrayQuit);
  m_trayIcon->setContextMenu(trayMenu);

  setTrayIcon();
  m_trayIcon->show();
}

void MainWindow::applyConfig()
{
  static const auto kProTitle = QStringLiteral("Deskflow-Pro");
  if (Settings::value(Settings::Gui::ShowVersionInTitle).toBool()) {
    setWindowTitle(QStringLiteral("%1 - %2").arg(kProTitle, kDisplayVersion));
  } else {
    setWindowTitle(kProTitle);
  }

  const auto host = Settings::value(Settings::Client::RemoteHost).toString();
  QSignalBlocker hostnameBlocker(ui->cbHostname);
  ui->cbHostname->clear();
  ui->cbHostname->addItems(Settings::value(Settings::Client::RecentRemoteHosts).toStringList());
  if (!host.isEmpty())
    ui->cbHostname->setCurrentText(host);

  updateFingerprintButton();
  setTrayIcon();

  if (const auto ip = Settings::value(Settings::Core::Interface).toString(); !ip.isEmpty()) {
    m_serverStartIPs = {ip};
    m_serverStartSuggestedIP = ip;
  }

  deskflow::gui::usecases::SymmetricMeshUseCase::prepareSymmetricStart(m_coreProcess, m_serverConfig);
  applyMeshAuthorityLayoutNotify();
  if (deskflow::gui::usecases::SymmetricMeshUseCase::isEnabled()) {
    QSignalBlocker serverBlocker(ui->rbModeServer);
    QSignalBlocker clientBlocker(ui->rbModeClient);
    ui->rbModeServer->setChecked(true);
    ui->rbModeClient->setChecked(false);
  }

  coreModeToggled(true);
}

void MainWindow::saveSettings() const
{
  if (ui->rbModeClient->isChecked()) {
    Settings::setValue(Settings::Core::CoreMode, Settings::CoreMode::Client);
  } else if (ui->rbModeServer->isChecked()) {
    Settings::setValue(Settings::Core::CoreMode, Settings::CoreMode::Server);
  }
  if (!ui->cbHostname->currentText().isEmpty()) {
    Settings::setValue(Settings::Client::RemoteHost, ui->cbHostname->currentText());
  }
  Settings::save();
}

void MainWindow::setTrayIcon()
{
  static const auto fallbackPath = QStringLiteral(":/icons/%1-%2/apps/64/%3");
  static const auto legacyIconPackId = QStringLiteral("deskflow");

  const auto trayResourceIcon = [&](QString resourceName) -> QIcon {
    if (resourceName.startsWith(QStringLiteral("org.deskflow.pro")))
      resourceName.replace(QStringLiteral("org.deskflow.pro"), QStringLiteral("org.deskflow.deskflow"));

    QIcon icon(fallbackPath.arg(kAppId, iconMode(), resourceName));
    if (icon.isNull())
      icon = QIcon(fallbackPath.arg(legacyIconPackId, iconMode(), resourceName));
    if (icon.isNull() && deskflow::platform::isMac()) {
      const QString bundleIcon =
          QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("../Resources/Deskflow.icns"));
      if (QFile::exists(bundleIcon))
        icon = QIcon(bundleIcon);
    }
    return icon;
  };

  QString themeIcon = kRevFqdnName;
  if (!Settings::value(Settings::Gui::SymbolicTrayIcon).toBool()) {
    QIcon icon = deskflow::platform::isMac() ? QIcon::fromTheme(themeIcon) : QIcon{};
    if (icon.isNull())
      icon = trayResourceIcon(themeIcon);
    m_trayIcon->setIcon(icon);
    return;
  }

  themeIcon.append(QStringLiteral("-symbolic"));

  if (deskflow::platform::isWindows()) {
    QSettings settings(
        QStringLiteral("HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize"),
        QSettings::NativeFormat
    );
    const QString theme = settings.value(QStringLiteral("SystemUsesLightTheme"), 1).toBool() ? QStringLiteral("light")
                                                                                             : QStringLiteral("dark");
    QIcon icon(fallbackPath.arg(kAppId, theme, themeIcon));
    if (icon.isNull())
      icon = trayResourceIcon(themeIcon);
    m_trayIcon->setIcon(icon);
    return;
  }

  const QString bundleIcnsPath =
      QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("../Resources/Deskflow.icns"));
  const QIcon bundleIcnsIcon = QFile::exists(bundleIcnsPath) ? QIcon(bundleIcnsPath) : QIcon{};

  auto icon = QIcon::fromTheme(themeIcon, trayResourceIcon(themeIcon));
  if (icon.isNull())
    icon = trayResourceIcon(themeIcon);
  const bool usingBundleColorIcon =
      deskflow::platform::isMac() && !bundleIcnsIcon.isNull() && icon.cacheKey() == bundleIcnsIcon.cacheKey();
  if (!usingBundleColorIcon)
    icon.setIsMask(true);
  m_trayIcon->setIcon(icon);
}

void MainWindow::handleLogLine(const QString &line)
{
  if (!m_logDock->isVisible() && !m_logDock->toggleViewAction()->isChecked()) {
    return;
  }
  m_logDock->appendLine(line);
}

void MainWindow::handleUnrecognisedClient(const QString &clientName)
{
  if (m_ignoredClients.contains(clientName)) {
    qDebug("ignoring %s:", qPrintable(clientName));
    return;
  }

  if (m_newClientPromptShowing || m_serverConfigDialogVisible)
    return;

  if (Settings::value(Settings::Server::ExternalConfig).toBool())
    return;

  if (m_serverConfig.isFull() || m_serverConfig.computerExists(clientName))
    return;

  m_newClientPromptShowing = true;

  showAndActivate();

  if (deskflow::gui::messages::showNewClientPrompt(this, clientName)) {
    serverConnectionConfigureClient(clientName);
  } else {
    m_ignoredClients.insert(clientName);
  }

  m_newClientPromptShowing = false;
}

void MainWindow::handleConnectionRefused(deskflow::core::ConnectionRefusal reason)
{
  if (reason != deskflow::core::ConnectionRefusal::AlreadyConnected)
    return;

  if (!isVisible() || m_clientErrorVisible)
    return;

  m_clientErrorVisible = true;
  showAndActivate();

  const auto address = Settings::value(Settings::Client::RemoteHost).toString();
  QMessageBox::warning(
      this, tr("%1 Connection Error").arg(kAppName),
      tr("<p>Failed to connect to the server '%1'.</p>"
         "<p>A Client with your name is already connected to the server.</p>"
         "Please ensure that you're using a unique name and that only a "
         "single instance of the client process is running.</p>")
          .arg(address)
  );

  m_clientErrorVisible = false;
}

void MainWindow::handleMissingKeyboardLayouts(const QString &layouts)
{
  if (Settings::value(Settings::Gui::IgnoreMissingKeyboardLayouts).toBool())
    return;

  QMessageBox msgBox(this);
  msgBox.setIcon(QMessageBox::Warning);
  msgBox.setWindowTitle(tr("Missing Keyboard Layouts"));
  msgBox.setText(tr("<p>Keyboard layout support requires matching layouts on all computers. "
                    "The following layouts from the other computer are not installed on this computer:</p>"
                    "<p><b>%1</b></p>"
                    "<p>Please install them to enable support for these layouts.</p>")
                     .arg(layouts));

  auto *checkBox = new QCheckBox(tr("Don't show this again"), &msgBox);
  msgBox.setCheckBox(checkBox);
  msgBox.exec();

  if (checkBox->isChecked()) {
    Settings::setValue(Settings::Gui::IgnoreMissingKeyboardLayouts, true);
  }
}

void MainWindow::handlePeerFingerprint(const QString &fingerprint)
{
  const auto sha256Text = QString(fingerprint).remove(':');
  const Fingerprint sha256 = {QCryptographicHash::Sha256, QByteArray::fromHex(sha256Text.toLatin1())};

  const bool isClient = m_coreProcess.mode() == CoreMode::Client;
  if ((isClient && m_checkedServers.contains(sha256Text)) || (!isClient && m_checkedClients.contains(sha256Text))) {
    qDebug("ignoring fingerprint, already handled");
    return;
  }

  FingerprintDatabase db;
  db.read(trustedFingerprintDatabase());

  if (db.isTrusted(sha256)) {
    qDebug("fingerprint is trusted");
    return;
  }

  if (deskflow::gui::usecases::SymmetricMeshUseCase::tryAutoTrustMeshPeerFingerprint(
          sha256, trustedFingerprintDatabase())) {
    if (isClient) {
      m_checkedServers.removeAll(sha256Text);
      if (!m_coreProcess.isStarted()) {
        m_coreProcess.start();
      }
    } else {
      m_checkedClients.removeAll(sha256Text);
    }
    return;
  }

  if (isClient) {
    m_checkedServers.append(sha256Text);
    m_coreProcess.stop();
  } else {
    m_checkedClients.append(sha256Text);
  }

  auto mode = isClient ? FingerprintDialogMode::Client : FingerprintDialogMode::Server;
  FingerprintDialog fingerprintDialog(this, m_fingerprint, mode, sha256);

  if (fingerprintDialog.exec() == QDialog::Accepted) {
    db.addTrusted(sha256);
    if (!db.write(trustedFingerprintDatabase())) {
      qCritical().noquote() << "unable to write fingerprint to db:" << trustedFingerprintDatabase();
      m_coreProcess.stop();
      return;
    }
    if (!isClient && deskflow::gui::usecases::SymmetricMeshUseCase::isEnabled()) {
      (void)deskflow::gui::usecases::SymmetricMeshUseCase::writeOutboundClientSettings(
          deskflow::common::adapters::peerEndpointStore().snapshot().effectivePeerHost());
    }
    if (isClient) {
      m_checkedServers.removeAll(sha256Text);
      m_coreProcess.start();
    } else {
      m_checkedClients.removeAll(sha256Text);
    }
  }
}

bool MainWindow::maybeHideToTray()
{
  if (!Settings::value(Settings::Gui::CloseToTray).toBool()) {
    return false;
  }

  if (Settings::value(Settings::Gui::CloseReminder).toBool()) {
    messages::showCloseReminder(this);
    Settings::setValue(Settings::Gui::CloseReminder, false);
  }
  Settings::setValue(Settings::Gui::WindowGeometry, geometry());
  qDebug() << "hiding to tray";
  hide();
  return true;
}

void MainWindow::closeEvent(QCloseEvent *event)
{
  if (event->spontaneous() && maybeHideToTray()) {
    event->ignore();
    return;
  }

  if (m_saveOnExit) {
    Settings::setValue(Settings::Gui::WindowGeometry, geometry());
    Settings::setValue(Settings::Gui::AutoStartCore, m_coreProcess.isStarted());
  }
  qDebug() << "quitting application";

  // any connected dock view acitons will be triggered
  // disconnect them before accepting the event
  disconnect(m_logDock->toggleViewAction(), &QAction::toggled, nullptr, nullptr);

  event->accept();
  QApplication::quit();
}

void MainWindow::showFirstConnectedMessage()
{
  if (Settings::value(Settings::Gui::ShownFirstConnectedMessage).toBool())
    return;
  Settings::setValue(Settings::Gui::ShownFirstConnectedMessage, true);
  messages::showFirstConnectedMessage(this);
}

void MainWindow::updateStatus()
{
  using enum ProcessState;
  const auto connection = m_coreProcess.connectionState();
  const auto process = m_coreProcess.processState();
  const bool isServer = (m_coreProcess.mode() == CoreMode::Server);
  if (process == Stopped || process == Started) {
    updateNetworkInfo();
    ui->btnEditName->setVisible(process == Stopped);
  }
  const auto dashModel = connectionDashboardModel();
  if (dashModel.symmetricMesh && process == ProcessState::Started) {
    m_statusBar->setSymmetricMeshStatusLine(
        deskflow::gui::usecases::ConnectionDashboardUseCase::symmetricSummaryLine(dashModel));
  } else {
    m_statusBar->setSymmetricMeshStatusLine({});
  }
  m_statusBar->setStatus(connection, process, isServer);
  if (isServer && process == ProcessState::Started && !m_groupPeerNames.isEmpty()) {
    m_statusBar->setServerClients(m_groupPeerNames);
  } else if (isServer && process == ProcessState::Started && dashModel.symmetricMesh &&
             m_groupPeerNames.isEmpty()) {
    m_statusBar->setServerClients({});
  }
}

void MainWindow::coreProcessStateChanged(ProcessState state)
{
  using enum ProcessState;
  refreshProConnectionUi();
  updateStatus();
  if (state == Started) {
    qDebug() << "recording that core has started";
    Settings::setValue(Settings::Gui::AutoStartCore, true);
    if (m_coreProcess.mode() == CoreMode::Server &&
        !deskflow::gui::usecases::SymmetricMeshUseCase::isEnabled() &&
        !Settings::value(Settings::Gui::ShownServerFirstStartMessage).toBool()) {
      qDebug() << "starting core server for first time";
      Settings::setValue(Settings::Gui::ShownServerFirstStartMessage, true);
      // Do not block the event loop — mesh outbound + core IPC must run immediately.
      QTimer::singleShot(0, this, [this] { messages::showFirstServerStartMessage(this); });
    } else if (m_coreProcess.mode() == CoreMode::Server &&
               deskflow::gui::usecases::SymmetricMeshUseCase::isEnabled() &&
               !Settings::value(Settings::Gui::ShownServerFirstStartMessage).toBool()) {
      Settings::setValue(Settings::Gui::ShownServerFirstStartMessage, true);
    }
    if (m_coreProcess.mode() == CoreMode::Server) {
      QTimer::singleShot(0, this, [this] {
        deskflow::gui::usecases::SymmetricMeshUseCase::startOutboundIfNeeded(m_coreProcess, m_meshOutboundPort,
                                                                             &m_meshPeerRediscovery);
        refreshProConnectionUi();
      });
      QTimer::singleShot(2500, this, [this] {
        deskflow::gui::usecases::SymmetricMeshUseCase::ensureOutboundRunning(m_coreProcess, m_meshOutboundPort,
                                                                             &m_meshPeerRediscovery);
        refreshProConnectionUi();
      });
    }
  }

  if (state == Started || state == Starting || state == RetryPending) {
    disconnect(ui->btnToggleCore, &QPushButton::clicked, m_actionStartCore, &QAction::trigger);
    connect(ui->btnToggleCore, &QPushButton::clicked, m_actionStopCore, &QAction::trigger, Qt::UniqueConnection);

    ui->btnRestartCore->setEnabled(true);
    m_actionStartCore->setVisible(false);
    m_actionRestartCore->setVisible(true);
    m_actionStopCore->setEnabled(true);

    if (state == Starting) {
      saveSettings();
    }

  } else {
    disconnect(ui->btnToggleCore, &QPushButton::clicked, m_actionStopCore, &QAction::trigger);
    connect(ui->btnToggleCore, &QPushButton::clicked, m_actionStartCore, &QAction::trigger, Qt::UniqueConnection);

    ui->btnRestartCore->setEnabled(false);
    m_actionStartCore->setVisible(true);
    m_actionRestartCore->setVisible(false);
    m_actionStopCore->setEnabled(false);
  }
  updateModeControlLabels();
}

void MainWindow::coreConnectionStateChanged(ConnectionState state)
{
  qDebug() << "core connection state changed:" << static_cast<int>(state);

  refreshProConnectionUi();
  updateStatus();

  // always assume connection is not secure when connection changes
  // to anything except connected. the only way the padlock shows is
  // when the correct TLS version string is detected.
  if (state != ConnectionState::Connected) {
    secureSocket(false);
  } else {
    // Connected: the discovery indicator has served its purpose.
    m_discoveryUiActive = false;
    m_statusBar->showDiscoveryStatus(QString());
    if (m_coreProcess.mode() == CoreMode::Client) {
      const QString peerLabel = [&]() -> QString {
        const auto paired = deskflow::common::adapters::peerEndpointStore().snapshot().lastPeerScreenName;
        if (!paired.isEmpty()) {
          return paired;
        }
        if (!m_serverConfig.getServerName().isEmpty()) {
          return m_serverConfig.getServerName();
        }
        return ui->cbHostname->currentText();
      }();
      if (!peerLabel.isEmpty() && !peerLabel.contains(QLatin1Char('.'))) {
        m_groupPeerNames = {peerLabel};
      } else if (!deskflow::common::adapters::peerEndpointStore().snapshot().lastPeerScreenName.isEmpty()) {
        m_groupPeerNames = {deskflow::common::adapters::peerEndpointStore().snapshot().lastPeerScreenName};
      }
      refreshProConnectionUi();
      if (const auto host = ui->cbHostname->currentText(); !host.isEmpty()) {
        QStringList recentHosts = Settings::value(Settings::Client::RecentRemoteHosts).toStringList();
        if (recentHosts.isEmpty() || recentHosts.first() != host) {
          recentHosts.removeAll(host);
          recentHosts.prepend(host);
          while (recentHosts.size() > 10) {
            recentHosts.removeLast();
          }
          Settings::setValue(Settings::Client::RecentRemoteHosts, recentHosts);
          QSignalBlocker hostnameBlocker(ui->cbHostname);
          ui->cbHostname->clear();
          ui->cbHostname->addItems(recentHosts);
          ui->cbHostname->setCurrentText(host);
        }
      }
    }
    if (isVisible()) {
      showFirstConnectedMessage();
    }
  }
}

void MainWindow::updateFingerprintButton()
{
  m_statusBar->setBtnFingerprintVisible(TlsUtility::isEnabled() && !m_fingerprint.data.isEmpty());
}

void MainWindow::hide()
{
  QMainWindow::hide();
  m_actionRestore->setVisible(true);
  m_actionMinimize->setVisible(false);
}

void MainWindow::changeEvent(QEvent *e)
{
  QMainWindow::changeEvent(e);
  if (e->type() == QEvent::PaletteChange) {
    updateIconTheme();
    setWindowIcon(QIcon::fromTheme(kRevFqdnName));
    setTrayIcon();
  } else if (e->type() == QEvent::LanguageChange) {
    ui->retranslateUi(this);
    updateModeControlLabels();
    updateNetworkInfo();
    updateStatus();
    serverClientsChanged({});
    updateText();
  }
}

bool MainWindow::eventFilter(QObject *obj, QEvent *event)
{
  if (obj != ui->lineEditName || event->type() != QEvent::KeyPress)
    return false;
  if (const auto keyEvent = static_cast<QKeyEvent *>(event); keyEvent->key() != Qt::Key_Escape)
    return false;
  ui->lineEditName->hide();
  ui->lblComputerName->show();
  ui->btnEditName->show();
  ui->lineEditName->setText(Settings::value(Settings::Core::ComputerName).toString());
  toggleCanRunCore(canRunCore());
  return true;
}

void MainWindow::updateText()
{
  m_menuFile->setTitle(tr("&File"));
  m_menuEdit->setTitle(tr("&Edit"));
  m_menuView->setTitle(tr("&View"));
  m_menuHelp->setTitle(tr("&Help"));

  m_actionMinimize->setText(tr("&Minimize to tray"));
  m_actionQuit->setText(tr("&Quit"));
  m_actionTrayQuit->setText(tr("&Quit"));
  //: %1 will be the replaced with the appname
  m_actionRestore->setText(tr("&Open %1").arg(kAppName));
  m_actionSettings->setText(tr("&Preferences"));
  m_actionStartCore->setText(tr("&Start"));
  m_actionRestartCore->setText(tr("Rest&art"));
  m_actionStopCore->setText(tr("S&top"));
  //: %1 will be the replaced with the appname
  m_actionAbout->setText(tr("About %1...").arg(kAppName));

  m_actionShowHelp->setText(tr("View &Help"));

  //: start / restart core shortcut
  m_actionStartCore->setShortcut(QKeySequence(tr("Ctrl+S")));
  m_actionRestartCore->setShortcut(QKeySequence(tr("Ctrl+S")));

  //: stop core shortcut
  m_actionStopCore->setShortcut(QKeySequence(tr("Ctrl+T")));

  if (deskflow::platform::isWindows()) {
    //: Quit shortcut
    m_actionQuit->setShortcut(QKeySequence(tr("Ctrl+Q")));
    m_actionTrayQuit->setShortcut(QKeySequence(tr("Ctrl+Q")));
  }
}

void MainWindow::showConfigureServer(const QString &message)
{
  deskflow::gui::usecases::ScreenLayoutUseCase::open(this, m_serverConfig, m_coreProcess, message);
}

void MainWindow::showConfigureClient()
{
  ClientConfigDialog dialog(this);
  if (dialog.exec() == QDialog::Accepted) {
    applyConfig();
    if (m_coreProcess.isStarted()) {
      m_coreProcess.restart();
    }
  }
}

void MainWindow::secureSocket(bool secureSocket)
{
  m_secureSocket = secureSocket;
  updateSecurityIcon(m_statusBar->securityIconVisible());
}

void MainWindow::updateComputerName()
{
  const auto computerName = Settings::value(Settings::Core::ComputerName).toString();
  ui->lblComputerName->setText(computerName);
  ui->lineEditName->setText(computerName);
  m_serverConfig.updateServerName();
  deskflow::mesh::rebindRuntimeInputRouter(computerName);
}

void MainWindow::showAndActivate()
{
  const auto wasVisible = isVisible();
#ifdef Q_OS_MACOS
  forceAppActive();
#endif
  showNormal();
  raise();
  activateWindow();
  m_actionRestore->setVisible(false);
  m_actionMinimize->setVisible(true);
  if (!wasVisible)
    restoreWindow();
}

void MainWindow::showHostNameEditor()
{
  ui->lineEditName->show();
  ui->lblComputerName->hide();
  ui->btnEditName->hide();
  toggleCanRunCore(false);
  ui->lineEditName->setFocus();
}

void MainWindow::setHostName()
{
  ui->lineEditName->hide();
  ui->lblComputerName->show();
  ui->btnEditName->show();
  toggleCanRunCore(canRunCore());

  QString text = ui->lineEditName->text();
  const auto computerName = Settings::value(Settings::Core::ComputerName).toString();

  if (text == computerName)
    return;

  const bool isServer = ui->rbModeServer->isChecked();
  bool existingComputer = false;
  if (isServer)
    existingComputer = serverConfig().computerExists(text);

  if (!ui->lineEditName->hasAcceptableInput() || text.isEmpty() || existingComputer) {
    blockSignals(true);
    ui->lineEditName->setText(computerName);
    blockSignals(false);

    const auto title = tr("Invalid Computer Name");
    QString body;
    if (existingComputer) {
      body = tr("Computer name already exists");
    } else {
      body =
          tr("The name you have chosen is invalid.\n\n"
             "Valid names:\n"
             "• Use letters and numbers\n"
             "• May also use _ or -\n"
             "• Are between 1 and 255 characters");
    }
    QMessageBox::information(this, title, body);
    return;
  }

  ui->lblComputerName->setText(ui->lineEditName->text());
  Settings::setValue(Settings::Core::ComputerName, ui->lineEditName->text());
  if (isServer)
    serverConfig().updateServerName();
  applyConfig();
}

QString MainWindow::trustedFingerprintDatabase() const
{
  const bool isClient = m_coreProcess.mode() == CoreMode::Client;
  return isClient ? Settings::tlsTrustedServersDb() : Settings::tlsTrustedClientsDb();
}

bool MainWindow::generateCertificate()
{
  const auto certificate = Settings::value(Settings::Security::Certificate).toString();
  if (!QFile::exists(certificate) && !TlsUtility::generateCertificate()) {
    return false;
  }

  m_fingerprint = {QCryptographicHash::Sha256, TlsUtility::certFingerprint()};
  updateFingerprintButton();
  return true;
}

void MainWindow::serverClientsChanged(const QStringList &clients)
{
  if (m_coreProcess.mode() != CoreMode::Server || !m_coreProcess.isStarted()) {
    return;
  }
  m_groupPeerNames = clients;
  m_statusBar->setServerClients(clients);
  refreshProConnectionUi();
}

void MainWindow::daemonIpcClientConnectionFailed()
{
  if (deskflow::gui::messages::showDaemonOffline(this)) {
    m_coreProcess.retryDaemon();
  }
}

void MainWindow::toggleCanRunCore(bool enableButtons)
{
  const bool isStarted = m_coreProcess.isStarted();
  ui->btnToggleCore->setEnabled(enableButtons);
  ui->btnRestartCore->setEnabled(enableButtons && isStarted);
  m_actionStartCore->setEnabled(enableButtons);
  m_actionStopCore->setEnabled(enableButtons && isStarted);
}

void MainWindow::remoteHostChanged(const QString &newRemoteHost)
{
  m_coreProcess.setAddress(newRemoteHost);
  refreshProConnectionUi();
  const bool autoDiscovery = Settings::value(Settings::Client::AutoServerDiscovery).toBool();
  toggleCanRunCore((!newRemoteHost.isEmpty() || autoDiscovery) && ui->rbModeClient->isChecked());
  if (newRemoteHost.isEmpty()) {
    Settings::setValue(Settings::Client::RemoteHost);
  } else {
    Settings::setValue(Settings::Client::RemoteHost, newRemoteHost);
  }
}

void MainWindow::updateIpLabel(const QStringList &addresses)
{
  const auto mode = m_coreProcess.mode();
  if (mode == CoreMode::None) {
    return;
  }

  static const auto colorText = QStringLiteral(R"(<span style="color:%1;">%2</span>)");
  const bool serverStarted = m_coreProcess.isStarted();
  const bool fixedIP = !Settings::value(Settings::Core::Interface).toString().isEmpty();

  if (!fixedIP && addresses.isEmpty() && !serverStarted || (serverStarted && m_serverStartSuggestedIP.isEmpty())) {
    ui->lblIpAddresses->setText(colorText.arg(palette().linkVisited().color().name(), tr("No IP Detected")));
    ui->lblIpAddresses->setToolTip(tr("Unable to detect an IP address. Check your network connection is active."));
    return;
  }

  QString labelText = fixedIP ? tr("Using IP: ") : tr("Suggested IP: ");
  QString toolTipText = tr("<p>If connecting via the hostname fails, try %1</p>");

  const bool filterIpList = (serverStarted || fixedIP);
  const QRegularExpression ipListFilter(filterIpList ? QStringLiteral("(%1)").arg(m_serverStartIPs.join("|")) : "");
  const QStringList ipList = addresses.filter(ipListFilter);

  bool IPValid = true;
  if (filterIpList && (m_serverStartSuggestedIP != m_currentIpAddress) || !ipList.contains(m_serverStartSuggestedIP)) {
    IPValid = !ipList.isEmpty();
  }

  if (IPValid) {
    m_currentIpAddress = ipList.first();
    labelText.append(m_currentIpAddress);
  } else {
    labelText.append(colorText.arg(palette().linkVisited().color().name(), m_serverStartSuggestedIP));
    toolTipText.append(tr("\nA bound IP is now invalid, you may need to restart the server."));
  }

  if (ipList.count() < 2 || fixedIP) {
    toolTipText = toolTipText.arg(tr("the suggested IP."));
  } else {
    toolTipText = toolTipText.arg(tr("one of the following IPs:<br/>%1").arg(ipList.join("<br/>")));
  }

  ui->lblIpAddresses->setText(labelText);
  ui->lblIpAddresses->setToolTip(mode == CoreMode::Server ? toolTipText : QString());
}

void MainWindow::updateTimeoutDelay(int newDelay)
{
  m_statusBar->setConnectionInterval(newDelay);
}

void MainWindow::onMeshPeerEndpointFromCore(const QString &args)
{
  if (!deskflow::gui::usecases::SymmetricMeshUseCase::isEnabled()) {
    return;
  }
  const QStringList parts = args.split(QLatin1Char(','));
  if (parts.size() < 3) {
    return;
  }
  bool portOk = false;
  const quint16 port = parts.at(2).toUShort(&portOk);
  if (!portOk) {
    return;
  }
  if (!deskflow::gui::usecases::MeshPeerRediscoveryUseCase::applyPeerEndpoint(parts.at(0), parts.at(1), port)) {
    deskflow::gui::usecases::SymmetricMeshUseCase::invalidateOutboundLaunchCache();
    deskflow::gui::usecases::SymmetricMeshUseCase::startOutboundIfNeeded(m_coreProcess, m_meshOutboundPort,
                                                                           &m_meshPeerRediscovery);
    refreshProConnectionUi();
    return;
  }
  m_lastDiscoveredHost = parts.at(1);
  m_meshPeerRediscovery.clearStalePeerReachability();
  QSignalBlocker hostnameBlocker(ui->cbHostname);
  if (ui->cbHostname->findText(parts.at(1)) < 0) {
    ui->cbHostname->addItem(parts.at(1));
  }
  ui->cbHostname->setCurrentText(parts.at(1));
  deskflow::gui::usecases::SymmetricMeshUseCase::invalidateOutboundLaunchCache();
  if (m_meshOutboundPort.isRunning()) {
    deskflow::gui::usecases::SymmetricMeshUseCase::stopOutbound(m_meshOutboundPort);
  }
  deskflow::gui::usecases::SymmetricMeshUseCase::startOutboundIfNeeded(m_coreProcess, m_meshOutboundPort,
                                                                       &m_meshPeerRediscovery);
  refreshProConnectionUi();
}

void MainWindow::serverDiscoveryStatus(const QString &status)
{
  // A stale retry can re-run discovery after the client is already connected.
  // Do not let it reintroduce the discovery label over a live connection.
  if (m_coreProcess.connectionState() == ConnectionState::Connected)
    return;

  if (status == QStringLiteral("searching")) {
    m_discoveryUiActive = true;
    refreshProConnectionUi();
    m_statusBar->showDiscoveryStatus(tr("Discovering server on the local network..."));
    return;
  }
  if (status == QStringLiteral("multiple")) {
    m_statusBar->showDiscoveryStatus(tr("Multiple servers found; select the address manually"));
    return;
  }
  if (status == QStringLiteral("socketError")) {
    m_statusBar->showDiscoveryStatus(tr("Server discovery unavailable; using the configured address"));
    return;
  }
  if (status.startsWith(QStringLiteral("found:"))) {
    const auto address = status.mid(QStringLiteral("found:").size());
    if (address.isEmpty()) {
      return;
    }
    m_lastDiscoveredHost = address;
    m_discoveryUiActive = false;
    refreshProConnectionUi();
    // Show what was discovered and pre-fill the host box so the user can see
    // which server is in use. Block signals to avoid re-triggering discovery.
    m_statusBar->showDiscoveryStatus(tr("Discovered server: %1").arg(address));
    if (m_coreProcess.mode() == CoreMode::Client) {
      QSignalBlocker hostnameBlocker(ui->cbHostname);
      ui->cbHostname->setCurrentText(address);
    }
    return;
  }
  // Unknown status: clear the indicator rather than showing stale text.
  m_statusBar->showDiscoveryStatus(QString());
}

void MainWindow::setHelpFilePath()
{
  const QString appPath = QCoreApplication::applicationDirPath();
  auto buildPath = QString("%1/../docs/HelpMain.md").arg(appPath);
  auto installPath = QString("%1/../share/doc/%2/HelpMain.md").arg(appPath, kAppId);
  if (deskflow::platform::isMac()) {
    installPath = QString("%1/../Resources/docs/HelpMain.md").arg(appPath);
    buildPath = QString("%1/../../../../docs/HelpMain.md").arg(appPath);
  } else if (deskflow::platform::isWindows()) {
    installPath = QString("%1/docs/HelpMain.md").arg(appPath);
  }

  buildPath = QDir::cleanPath(buildPath);
  installPath = QDir::cleanPath(installPath);

  if (QFile::exists(installPath))
    m_helpPath = QUrl::fromLocalFile(installPath);
  else if (QFile::exists(buildPath))
    m_helpPath = QUrl::fromLocalFile(buildPath);
  else
    m_helpPath = kUrlWiki;
}

void MainWindow::showHelpViewer() const
{
  if (m_helpPath.isLocalFile()) {
    HelpDialog dialogHelp(this->centralWidget(), m_helpPath);
    dialogHelp.exec();
  } else {
    QDesktopServices::openUrl(m_helpPath);
  }
}

bool MainWindow::canRunCore() const
{
  const auto mode = m_coreProcess.mode();
  const bool isServer = mode == Settings::CoreMode::Server;
  const bool isClient = mode == Settings::CoreMode::Client;
  if (isServer) {
    return true;
  }
  if (!isClient) {
    return false;
  }
  // With automatic discovery an address is optional.
  const bool autoDiscovery = Settings::value(Settings::Client::AutoServerDiscovery).toBool();
  return autoDiscovery || !ui->cbHostname->currentText().isEmpty();
}
