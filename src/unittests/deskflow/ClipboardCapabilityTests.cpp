/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/clipboard/CapabilityRegistry.h"
#include "deskflow/clipboard/TransferPolicy.h"

#include <QtTest>

class ClipboardCapabilityTests : public QObject
{
  Q_OBJECT

private Q_SLOTS:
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
};

QTEST_MAIN(ClipboardCapabilityTests)
#include "ClipboardCapabilityTests.moc"