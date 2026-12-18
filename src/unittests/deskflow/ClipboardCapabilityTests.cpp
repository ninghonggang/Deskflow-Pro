/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "base/Log.h"
#include "deskflow/clipboard/CapabilityRegistry.h"
#include "deskflow/clipboard/ClipboardOrchestrator.h"
#include "deskflow/clipboard/NullClipboardHost.h"
#include "deskflow/clipboard/TransferPolicy.h"

#include <QtTest>

class ClipboardCapabilityTests : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void initTestCase()
  {
    m_log.setFilter(LogLevel::Level::Error);
  }

  void lazyWhenAllPeersAndPrimaryCapable()
  {
    deskflow::clipboard::CapabilityRegistry registry;
    registry.setLocalPrimaryCapabilities(deskflow::clipboard::kLocalMacFileCapabilities);
    registry.setPeerCapabilities("win", deskflow::clipboard::kProtoFileClipLazy);
    QVERIFY(deskflow::clipboard::TransferPolicy::effectiveLazyFileClipboard(registry, {"win"}));
  }

  void eagerWhenPeerLacksProto()
  {
    deskflow::clipboard::CapabilityRegistry registry;
    registry.setLocalPrimaryCapabilities(deskflow::clipboard::kLocalMacFileCapabilities);
    registry.setPeerCapabilities("old", 0);
    QVERIFY(!deskflow::clipboard::TransferPolicy::effectiveLazyFileClipboard(registry, {"old"}));
  }

  void serverSyncLazyFileClipboard_writesEnabledFlag()
  {
    using namespace deskflow::clipboard;
    ClipboardOrchestrator::syncClientLazyFileClipboard(false, 0);
    CapabilityRegistry registry;
    registry.setLocalPrimaryCapabilities(kLocalMacFileCapabilities);
    registry.setPeerCapabilities("win", kProtoFileClipLazy);
    NullClipboardHost host;
    ClipboardOrchestrator orchestrator(registry, host);
    orchestrator.syncLazyFileClipboard({"win"});
    QVERIFY(ClipboardOrchestrator::lazyFileClipboardEnabled());
    orchestrator.syncLazyFileClipboard({});
    QVERIFY(!ClipboardOrchestrator::lazyFileClipboardEnabled());
  }

  void clientLazyDecision_serverAndLocalCaps()
  {
    using namespace deskflow::clipboard;
    ClipboardOrchestrator::syncClientLazyFileClipboard(false, 0);
    QVERIFY(!ClipboardOrchestrator::lazyFileClipboardEnabled());

    ClipboardOrchestrator::syncClientLazyFileClipboard(
        true, kLocalMacFileCapabilities
    );
    QVERIFY(ClipboardOrchestrator::lazyFileClipboardEnabled());

    ClipboardOrchestrator::syncClientLazyFileClipboard(true, kPlatformFileRead);
    QVERIFY(!ClipboardOrchestrator::lazyFileClipboardEnabled());

    ClipboardOrchestrator::syncClientLazyFileClipboard(false, kLocalMacFileCapabilities);
    QVERIFY(!ClipboardOrchestrator::lazyFileClipboardEnabled());
  }

private:
  Log m_log;
};

QTEST_MAIN(ClipboardCapabilityTests)
#include "ClipboardCapabilityTests.moc"