/*
 * Deskflow-Pro — secondary deskflow-core client for symmetric mesh (3b-α)
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include <QObject>
#include <QProcess>
#include <QFile>

namespace deskflow::gui {

class MeshOutboundProcess : public QObject
{
  Q_OBJECT

public:
  explicit MeshOutboundProcess(QObject *parent = nullptr);

  [[nodiscard]] bool isRunning() const;
  [[nodiscard]] bool isPeerConnected() const;
  void start(const QString &settingsFilePath);
  void stop();
  // Fallback when child logs go to a file: probe ESTABLISHED to peer :24800 (symmetric mesh).
  void notePeerLinkEstablished();

Q_SIGNALS:
  void logLine(const QString &line);
  void peerConnectionChanged(bool connected);
  //! Outbound deskflow-core process stopped (crash, kill, or handshake giving up).
  void processEnded(int exitCode);

private:
  void attachProcess(QProcess *process);
  void refreshLogPreferences();

  QProcess *m_process = nullptr;
  QFile m_logFile;
  bool m_peerConnected = false;
  bool m_showCoreDebug = false;
};

} // namespace deskflow::gui