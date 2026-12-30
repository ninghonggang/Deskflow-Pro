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

  void decide_fileLaneLazyWhenCapable()
  {
    using namespace deskflow::clipboard;
    CapabilityRegistry registry;
    registry.setLocalPrimaryCapabilities(kLocalMacFileCapabilities);
    registry.setPeerCapabilities("win", kProtoFileClipLazy);
    const auto d = TransferPolicy::decide(registry, {"win"}, true);
    QCOMPARE(d.lane, ClipboardTransferLane::File);
    QVERIFY(d.lazyFile);
  }

  void decide_nonFilePayloadStaysTextLane()
  {
    using namespace deskflow::clipboard;
    CapabilityRegistry registry;
    registry.setLocalPrimaryCapabilities(kLocalMacFileCapabilities);
    registry.setPeerCapabilities("win", kProtoFileClipLazy);
    const auto d = TransferPolicy::decide(registry, {"win"}, false);
    QCOMPARE(d.lane, ClipboardTransferLane::Text);
    QVERIFY(!d.lazyFile);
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
    CapabilityRegistry registry;
    registry.setLocalPrimaryCapabilities(kLocalMacFileCapabilities);
    registry.setPeerCapabilities("win", kProtoFileClipLazy);
    NullClipboardHost host;
    ClipboardOrchestrator orchestrator(registry, host);
    orchestrator.syncLazyFileClipboard({"win"});
    QVERIFY(orchestrator.lazyFileClipboardEnabled());
    orchestrator.syncLazyFileClipboard({});
    QVERIFY(!orchestrator.lazyFileClipboardEnabled());
  }

  void clientLazyDecision_serverAndLocalCaps()
  {
    using namespace deskflow::clipboard;
    QVERIFY(!TransferPolicy::clientEffectiveLazyFileClipboard(false, 0));

    QVERIFY(TransferPolicy::clientEffectiveLazyFileClipboard(true, kLocalMacFileCapabilities));

    QVERIFY(!TransferPolicy::clientEffectiveLazyFileClipboard(true, kPlatformFileRead));

    QVERIFY(!TransferPolicy::clientEffectiveLazyFileClipboard(false, kLocalMacFileCapabilities));
  }

private:
  Log m_log;
};

QTEST_MAIN(ClipboardCapabilityTests)
#include "ClipboardCapabilityTests.moc"