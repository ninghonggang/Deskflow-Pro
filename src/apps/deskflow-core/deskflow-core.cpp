/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2025 Chris Rizzitello <sithlord48@gmail.com>
 * SPDX-FileCopyrightText: (C) 2012 - 2016, 2025 - 2026 Synergy App Ltd
 * SPDX-FileCopyrightText: (C) 2002 Chris Schoeneman
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "CoreArgParser.h"

#include "arch/Arch.h"
#include "base/EventQueue.h"
#include "base/Log.h"
#include "common/Constants.h"
#include "common/ExitCodes.h"
#include "common/MeshOutboundInstanceLock.h"
#include "common/Settings.h"
#include "deskflow/ClientApp.h"
#include "deskflow/ServerApp.h"
#include "deskflow/ipc/CoreIpcServer.h"
#include "deskflow/ipc/MeshOutboundIpcServer.h"

#if defined(Q_OS_WIN)
#include "arch/win32/ArchMiscWindows.h"
#endif

#include <cstdio>
#include <memory>

#include <QApplication>
#include <QFileInfo>
#include <QLockFile>
#include <QSharedMemory>
#include <QTextStream>
#include <QThread>

void qtMessageHandler(QtMsgType type, const QMessageLogContext &context, const QString &message)
{
  const auto utf8 = message.toUtf8();
  switch (type) {
  case QtDebugMsg:
    CLOG->print(context.file, context.line, CLOG_TAG_DEBUG "%s", utf8.constData());
    break;
  case QtInfoMsg:
    CLOG->print(context.file, context.line, CLOG_TAG_INFO "%s", utf8.constData());
    break;
  case QtWarningMsg:
    CLOG->print(context.file, context.line, CLOG_TAG_WARN "%s", utf8.constData());
    break;
  case QtCriticalMsg:
    CLOG->print(context.file, context.line, CLOG_TAG_ERR "%s", utf8.constData());
    break;
  case QtFatalMsg:
    CLOG->print(context.file, context.line, CLOG_TAG_CRIT "%s", utf8.constData());
    break;
  }
  if (type == QtFatalMsg) {
    abort();
  }
}

void showHelp(const CoreArgParser &parser)
{
  QTextStream(stdout) << parser.helpText();
}

App *createApp(const CoreArgParser &parser, EventQueue &events, const QString &processName)
{
  if (parser.serverMode()) {
    return new ServerApp(&events, processName);
  } else if (parser.clientMode()) {
    return new ClientApp(&events, processName);
  }
  return nullptr;
}

int main(int argc, char **argv)
{
#if defined(Q_OS_WIN)
  ArchMiscWindows::setInstanceWin32(GetModuleHandle(nullptr));
#endif

  QApplication::setApplicationName(QStringLiteral("%1 Core").arg(kAppName));
  QApplication app(argc, argv);

  Arch arch;
  arch.init();

  Log log;
  qInstallMessageHandler(qtMessageHandler);

  CoreArgParser parser(QCoreApplication::arguments());

  // Print any parser errors
  if (!parser.errorText().isEmpty()) {
    QTextStream(stdout) << parser.errorText() << "\n";
  }

  if (parser.help()) {
    showHelp(parser);
    return s_exitSuccess;
  }

  if (parser.version()) {
    QTextStream(stdout) << parser.versionText();
    return s_exitSuccess;
  }

  parser.parse();

  std::unique_ptr<QLockFile> meshOutboundLock;
  if (!parser.singleInstanceOnly() && parser.clientMode()) {
    const QString lockPath = deskflow::mesh::outboundInstanceLockPath(Settings::settingsFile());
    meshOutboundLock = std::make_unique<QLockFile>(lockPath);
    meshOutboundLock->setStaleLockTime(0);
    if (!meshOutboundLock->tryLock(100)) {
      LOG_WARN(
          "mesh outbound already running for settings %s", qPrintable(Settings::settingsFile())
      );
      return s_exitDuplicate;
    }
  }

  // Mesh-outbound child logs through QProcess pipes; block buffering delays peer detection.
  if (!parser.singleInstanceOnly()) {
    setvbuf(stderr, nullptr, _IONBF, 0);
    setvbuf(stdout, nullptr, _IONBF, 0);
  }

  // Primary server/client instance: one deskflow-core per machine via shared memory.
  // Mesh outbound uses `client --new-instance` and must not touch this segment (attach/detach
  // races with the primary core and can trip s_exitDuplicate or kill the listener).
  if (parser.singleInstanceOnly()) {
    QSharedMemory sharedMemory(kCoreIpcName);

    if (sharedMemory.attach())
      sharedMemory.detach();

    if (!sharedMemory.create(1)) {
      LOG_WARN("an instance of deskflow core is already running");
      return s_exitDuplicate;
    }
  }

  EventQueue events;
  const auto processName = QFileInfo(argv[0]).fileName();

  App *coreApp = createApp(parser, events, processName);

  // Mesh outbound uses `client --new-instance`; it must not bind the primary core IPC socket
  // or the GUI adopts the wrong process and stops outbound (startup appears broken).
  deskflow::core::ipc::CoreIpcServer *ipcServer = nullptr;
  deskflow::core::ipc::MeshOutboundIpcServer *meshOutboundIpcServer = nullptr;
  if (parser.singleInstanceOnly()) {
    ipcServer = new deskflow::core::ipc::CoreIpcServer(&app); // NOSONAR - Qt managed
    QObject::connect(
        ipcServer, &deskflow::core::ipc::IpcServer::stopProcessRequested, coreApp, &App::quit, Qt::DirectConnection
    );
    ipcServer->listen();
  } else {
    meshOutboundIpcServer = new deskflow::core::ipc::MeshOutboundIpcServer(&app); // NOSONAR - Qt managed
    meshOutboundIpcServer->listen();
  }

  QThread coreThread;
  QObject::connect(&coreThread, &QThread::finished, &app, &QApplication::quit);
  coreApp->run(coreThread);

  int exitCode = QApplication::exec();
  coreThread.wait();

  if (exitCode == s_exitSuccess) {
    exitCode = coreApp->getExitCode();
  }
  delete coreApp;

  LOG_DEBUG("core exited, code: %d", exitCode);
  return exitCode;
}
