/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "core/MeshOutboundProcess.h"

#include "common/Constants.h"
#include "common/MeshOutboundInstanceLock.h"
#include "common/Settings.h"
#include "common/adapters/QtLocalAddressProbe.h"
#include "deskflow/mesh/MeshGroupRegistryBuilder.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>

namespace deskflow::gui {

namespace {
QString coreBinaryPath()
{
  return QStringLiteral("%1/%2").arg(QCoreApplication::applicationDirPath(), kCoreBinName);
}
} // namespace

MeshOutboundProcess::MeshOutboundProcess(QObject *parent) : QObject(parent)
{
  refreshLogPreferences();
  connect(Settings::instance(), &Settings::settingsChanged, this, [this](const QString &key) {
    if (key == Settings::Gui::LogShowCoreDebug) {
      refreshLogPreferences();
    }
  });
}

void MeshOutboundProcess::refreshLogPreferences()
{
  m_showCoreDebug = Settings::value(Settings::Gui::LogShowCoreDebug).toBool();
}

bool MeshOutboundProcess::isRunning() const
{
  return m_process && m_process->state() != QProcess::NotRunning;
}

bool MeshOutboundProcess::isPeerConnected() const
{
  return m_peerConnected;
}

void MeshOutboundProcess::attachProcess(QProcess *process)
{
  auto setPeerConnected = [this](bool connected) {
    if (m_peerConnected == connected) {
      return;
    }
    m_peerConnected = connected;
    Q_EMIT peerConnectionChanged(connected);
  };

  auto handleLine = [this, setPeerConnected](const QString &line) {
    if (m_logFile.isOpen()) {
      m_logFile.write(line.toUtf8());
      m_logFile.write("\n");
    }
    const bool debugLine =
        line.contains(QStringLiteral("] DEBUG:")) || line.contains(QStringLiteral("] VERBOSE:"));
    if (m_showCoreDebug || !debugLine) {
      Q_EMIT logLine(QStringLiteral("[mesh-out] ") + line);
    }

    if (line.contains(QStringLiteral("connecting to server"), Qt::CaseInsensitive)) {
      qInfo("mesh outbound: dialing peer (handshake starting)");
    } else if (line.contains(QStringLiteral("connected, waiting for hello"), Qt::CaseInsensitive)) {
      qInfo("mesh outbound: TCP up, waiting for hello");
    } else if (line.contains(QStringLiteral("saying hello back"), Qt::CaseInsensitive)) {
      qInfo("mesh outbound: sent hello back");
    } else if (line.contains(QStringLiteral("discovered server at"), Qt::CaseInsensitive)) {
      const auto marker = QStringLiteral("discovered server at ");
      const int pos = line.indexOf(marker, 0, Qt::CaseInsensitive);
      if (pos >= 0) {
        const QString host = line.mid(pos + marker.size()).trimmed().section(QLatin1Char(':'), 0, 0);
        static const deskflow::common::adapters::QtLocalAddressProbe kLocalProbe;
        if (!host.isEmpty() && !deskflow::mesh::MeshGroupRegistryBuilder::isLocalPeerHost(host, kLocalProbe)) {
          Settings::setValue(Settings::Pairing::LastPeerHost, host);
          Settings::setValue(Settings::Client::RemoteHost, host);
          Settings::save(false);
          qInfo("mesh outbound: discovered peer at %s", qPrintable(host));
        }
      }
    } else if (line.contains(QStringLiteral("connected to server"), Qt::CaseInsensitive)) {
      setPeerConnected(true);
    } else if (line.contains(QStringLiteral("server already has a connected client"), Qt::CaseInsensitive) ||
               line.contains(QStringLiteral("server has incompatible version"), Qt::CaseInsensitive) ||
               line.contains(QStringLiteral("server refused client"), Qt::CaseInsensitive) ||
               line.contains(QStringLiteral("protocol error"), Qt::CaseInsensitive)) {
      qWarning("mesh outbound handshake failed: %s", qPrintable(line.trimmed()));
      setPeerConnected(false);
    } else if (line.contains(QStringLiteral("disconnected from server"), Qt::CaseInsensitive) ||
               line.contains(QStringLiteral("disconnected"), Qt::CaseInsensitive) ||
               line.contains(QStringLiteral("failed to connect"), Qt::CaseInsensitive) ||
               line.contains(QStringLiteral("connection failed"), Qt::CaseInsensitive) ||
               line.contains(QStringLiteral("connection timed out"), Qt::CaseInsensitive)) {
      setPeerConnected(false);
    }
  };
  connect(process, &QProcess::readyReadStandardOutput, this, [process, handleLine] {
    const auto lines = QString::fromUtf8(process->readAllStandardOutput()).split(QLatin1Char('\n'), Qt::SkipEmptyParts);
    for (const auto &line : lines) {
      handleLine(line);
    }
  });
  connect(process, &QProcess::readyReadStandardError, this, [process, handleLine] {
    const auto lines = QString::fromUtf8(process->readAllStandardError()).split(QLatin1Char('\n'), Qt::SkipEmptyParts);
    for (const auto &line : lines) {
      handleLine(line);
    }
  });
  connect(process, &QProcess::finished, this, [this, process](int exitCode, QProcess::ExitStatus) {
    qInfo("mesh outbound core exited with code %d", exitCode);
    if (m_peerConnected) {
      m_peerConnected = false;
      Q_EMIT peerConnectionChanged(false);
    }
    if (m_process == process) {
      m_process = nullptr;
    }
    process->deleteLater();
    Q_EMIT processEnded(exitCode);
  });
}

void MeshOutboundProcess::start(const QString &settingsFilePath)
{
  if (settingsFilePath.isEmpty() || !QFile::exists(settingsFilePath)) {
    qWarning("mesh outbound: missing settings file");
    return;
  }

  if (isRunning()) {
    qDebug("mesh outbound: already running");
    return;
  }

  if (deskflow::mesh::isOutboundInstanceLockHeld(settingsFilePath)) {
    qInfo("mesh outbound: another core holds the outbound lock, not spawning");
    return;
  }

  m_peerConnected = false;

  const auto binary = coreBinaryPath();
  if (!QFile::exists(binary)) {
    qWarning("mesh outbound: core binary not found at %s", qPrintable(binary));
    return;
  }

  auto *process = new QProcess(this);
  m_process = process;
  process->setProcessChannelMode(QProcess::MergedChannels);
  attachProcess(process);

  QStringList args;
  args << QStringLiteral("client") << QStringLiteral("--new-instance") << QStringLiteral("-s")
       << settingsFilePath;

  const QString logPath = QDir::home().filePath(QStringLiteral("mesh-outbound.log"));
  if (m_logFile.isOpen()) {
    m_logFile.close();
  }
  m_logFile.setFileName(logPath);
  if (!m_logFile.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text)) {
    qWarning("mesh outbound: cannot open log %s", qPrintable(logPath));
  }
  qInfo("mesh outbound: starting %s (log %s)", qPrintable(binary), qPrintable(logPath));
  process->start(binary, args);
}

void MeshOutboundProcess::notePeerLinkEstablished()
{
  if (m_peerConnected) {
    return;
  }
  m_peerConnected = true;
  Q_EMIT peerConnectionChanged(true);
}

void MeshOutboundProcess::stop()
{
  QProcess *process = m_process;
  if (process == nullptr) {
    return;
  }
  m_process = nullptr;

  if (process->state() != QProcess::NotRunning) {
    process->terminate();
    if (!process->waitForFinished(4000)) {
      process->kill();
      process->waitForFinished(2000);
    }
    // `finished` handler owns deleteLater()
  } else {
    process->deleteLater();
  }
  if (m_peerConnected) {
    m_peerConnected = false;
    Q_EMIT peerConnectionChanged(false);
  }
  if (m_logFile.isOpen()) {
    m_logFile.close();
  }
}

} // namespace deskflow::gui