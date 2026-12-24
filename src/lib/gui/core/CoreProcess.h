/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2025 Chris Rizzitello <sithlord48@gmail.com>
 * SPDX-FileCopyrightText: (C) 2024 - 2025 Synergy App Ltd
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "common/Enums.h"
#include "common/Settings.h"
#include "gui/FileTail.h"
#include "gui/config/ServerConfig.h"

#include <QMutex>
#include <QObject>
#include <QProcess>
#include <QTimer>

#include <functional>

namespace deskflow::gui {

namespace ipc {
class CoreIpcClient;
class DaemonIpcClient;
class MeshOutboundIpcClient;
} // namespace ipc

class CoreProcess : public QObject
{
  using ConnectionState = deskflow::core::ConnectionState;
  using ProcessMode = Settings::ProcessMode;
  using ProcessState = deskflow::core::ProcessState;
  Q_OBJECT

public:
  enum class Error
  {
    AddressMissing,
    StartFailed
  };

  explicit CoreProcess(const ServerConfig &serverConfig);

  void start(std::optional<ProcessMode> processMode = std::nullopt);
  void stop(std::optional<ProcessMode> processMode = std::nullopt);
  void restart();
  void cleanup();
  void applyLogLevel();
  void clearSettings();
  void retryDaemon();
  //! Tells the core to stop the running file transfer (Cancel button).
  void cancelClipboardTransfer();
  //! Informs primary server core of mesh-outbound peer session (D-01).
  void syncMeshOutboundPeerState(bool connected);

  // getters
  Settings::CoreMode mode() const
  {
    return m_mode;
  }
  QString secureSocketVersion() const
  {
    return m_secureSocketVersion;
  }
  bool isStarted() const;
  /** Desktop QProcess spawned and still alive (not merely in Starting / IPC probe). */
  bool isDesktopCoreProcessAlive() const;
  ProcessState processState() const
  {
    return m_processState;
  }
  ConnectionState connectionState() const
  {
    return m_connectionState;
  }

  // setters
  void setAddress(const QString &address)
  {
    m_address = correctedAddress(address);
  }
  void setMode(Settings::CoreMode mode)
  {
    m_mode = mode;
  }

Q_SIGNALS:
  void error(deskflow::gui::CoreProcess::Error error);
  void logLine(const QString &line);
  void connectionStateChanged(deskflow::core::ConnectionState state);
  void processStateChanged(deskflow::core::ProcessState state);
  /** Desktop core IPC is up (safe to start mesh-outbound after this). */
  void coreIpcConnected();
  void secureSocket(bool enabled);
  void daemonIpcClientConnectionFailed();
  void connectedClientsChanged(const QStringList &clients);
  void securityLevelChanged(QString securityLevel);
  void unrecognisedClient(const QString &clientName);
  void connectionRefused(deskflow::core::ConnectionRefusal reason);
  void retryIn(int seconds);
  void serverDiscoveryStatus(const QString &status);
  /** screenName,host,port from core UDP peerAnnounce. */
  void peerAnnounceReceived(const QString &args);
  /** screenName,host,port from inbound TCP mesh client (reverse dial). */
  void meshPeerEndpointReceived(const QString &args);
  void peerFingerprint(const QString &fingerprint);
  void missingKeyboardLayouts(const QString &layouts);
  void clipboardSending(qint64 bytes, const QString &peer);
  void clipboardPreparing(const QString &peer);
  void clipboardPreparingCancelled();
  void clipboardProgress(const QString &direction, qint64 sent, qint64 total, const QString &peer);
  void clipboardSent(const QString &peer);
  void clipboardReceiving(qint64 bytes, const QString &peer);
  void clipboardReceived(const QString &peer);
  void clipboardOverLimit(qint64 bytes, qint64 limit);
  //! A file transfer failed; \p direction is "sending" or "receiving",
  //! \p reason one of source_unavailable / verify_failed / timeout / disconnected / superseded / cancelled / failed.
  void clipboardFailed(const QString &peer, const QString &direction, const QString &reason);
  void activeComputerChanged(const QString &screenName);
  /** Args: revision|layoutJson from core IPC. */
  void meshAuthorityLayoutChanged(const QString &args);
  /** reclaim = primary only; disconnect = stop mesh-outbound. */
  void meshPanicRequested(const QString &mode);

private Q_SLOTS:
  void onProcessFinished(int exitCode, QProcess::ExitStatus);
  void onProcessReadyReadStandardOutput();
  void onProcessReadyReadStandardError();
  void onCoreIpcMessageReceived(const QString &command, const QString &args);
  void daemonIpcClientConnected();

private:
  void startForegroundProcess(const QStringList &args);
  void startProcessFromDaemon();
  void stopForegroundProcess();
  void stopProcessFromDaemon();
  QPair<bool, QString> persistServerConfig() const;
  void setConnectionState(ConnectionState state);
  void setProcessState(ProcessState state);
  bool checkSecureSocket(const QString &line);
  void handleLogLines(const QString &text);
  void refreshLogPreferences();
  QString correctedAddress(const QString &address) const;
  void setupDaemonLogTail(const QString &logPath);
  void checkExistingProcess(const std::function<void()> &onNotFound = {});
  void connectToCoreIpc();
  static QString makeQuotedArgs(const QString &app, const QStringList &args);
  static QString processModeToString(const Settings::ProcessMode mode);
  static QString processStateToString(const CoreProcess::ProcessState state);
  static QString wrapIpv6(const QString &address);

  const ServerConfig &m_serverConfig;
  QString m_address;
  ProcessState m_processState = ProcessState::Stopped;
  ConnectionState m_connectionState = ConnectionState::Disconnected;
  Settings::CoreMode m_mode = Settings::CoreMode::None;
  QMutex m_processMutex;
  QString m_secureSocketVersion;
  std::optional<ProcessMode> m_lastProcessMode = std::nullopt;
  QTimer m_retryTimer;
  deskflow::gui::ipc::CoreIpcClient *m_coreIpcClient = nullptr;
  deskflow::gui::ipc::MeshOutboundIpcClient *m_meshOutboundIpcClient = nullptr;
  deskflow::gui::ipc::DaemonIpcClient *m_daemonIpcClient = nullptr;
  FileTail *m_daemonFileTail = nullptr;
  QProcess *m_process = nullptr;
  QString m_appPath;
  bool m_showCoreDebug = false;
};

} // namespace deskflow::gui
