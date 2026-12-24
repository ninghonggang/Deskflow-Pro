/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/clipboard/ClipboardOwnership.h"

#include <QtTest>

class BaseClientProxy;

class ClipboardOwnershipTests : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void ignoresEchoGrabForRemoteOfferInstall()
  {
    BaseClientProxy *primary = reinterpret_cast<BaseClientProxy *>(1);
    BaseClientProxy *remote = reinterpret_cast<BaseClientProxy *>(2);
    QVERIFY(deskflow::clipboard::shouldIgnoreFileOfferEchoGrab(
        remote, primary, remote, true, 5, 5, 5, deskflow::clipboard::ClipboardOwnershipOrigin::RemoteOfferInstall
    ));
  }

  void acceptsGrabWhenSeqAdvanced()
  {
    BaseClientProxy *primary = reinterpret_cast<BaseClientProxy *>(1);
    BaseClientProxy *remote = reinterpret_cast<BaseClientProxy *>(2);
    QVERIFY(!deskflow::clipboard::shouldIgnoreFileOfferEchoGrab(
        remote, primary, remote, true, 5, 5, 6, deskflow::clipboard::ClipboardOwnershipOrigin::RemoteOfferInstall
    ));
  }
};

QTEST_MAIN(ClipboardOwnershipTests)
#include "ClipboardOwnershipTests.moc"