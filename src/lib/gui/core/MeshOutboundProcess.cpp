/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "core/MeshOutboundProcess.h"

#include "common/Constants.h"

#include <QCoreApplication>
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
}

bool MeshOutboundProcess::isRunning() const
{
  return m_process && m_process->state() != QProcess::NotRunning;
}

void MeshOutboundProcess::attachProcess(QProcess *process)
{
  connect(process, &QProcess::readyReadStandardOutput, this, [this, process] {
    const auto prefix = QStringLiteral("[mesh-out] ");
    const auto lines = QString::fromUtf8(process->readAllStandardOutput()).split(QLatin1Char('\n'), Qt::SkipEmptyParts);
    for (const auto &line : lines) {
      Q_EMIT logLine(prefix + line);
    }
  });
  connect(process, &QProcess::readyReadStandardError, this, [this, process] {
    const auto prefix = QStringLiteral("[mesh-out] ");
    const auto lines = QString::fromUtf8(process->readAllStandardError()).split(QLatin1Char('\n'), Qt::SkipEmptyParts);
    for (const auto &line : lines) {
      Q_EMIT logLine(prefix + line);
    }
  });
  connect(process, &QProcess::finished, this, [this](int exitCode, QProcess::ExitStatus) {
    qInfo("mesh outbound core exited with code %d", exitCode);
    m_process = nullptr;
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

  const auto binary = coreBinaryPath();
  if (!QFile::exists(binary)) {
    qWarning("mesh outbound: core binary not found at %s", qPrintable(binary));
    return;
  }

  auto *process = new QProcess(this);
  m_process = process;
  attachProcess(process);

  QStringList args;
  args << QStringLiteral("client") << QStringLiteral("--new-instance") << QStringLiteral("-s")
       << settingsFilePath;

  qInfo("mesh outbound: starting %s", qPrintable(binary));
  process->start(binary, args);
}

void MeshOutboundProcess::stop()
{
  if (!m_process) {
    return;
  }

  if (m_process->state() == QProcess::Running) {
    m_process->terminate();
  }
  m_process->deleteLater();
  m_process = nullptr;
}

} // namespace deskflow::gui