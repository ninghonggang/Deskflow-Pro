/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/clipboard/CapabilityRegistry.h"
#include "deskflow/clipboard/ClipboardChangeNotifier.h"
#include "deskflow/clipboard/ClipboardOrchestrator.h"
#include "deskflow/clipboard/ClipboardSequence.h"
#include "deskflow/clipboard/ClipboardTransferGate.h"
#include "base/Log.h"
#include "deskflow/clipboard/NullClipboardHost.h"
#include "deskflow/clipboard/TimeWindowEchoPolicy.h"

#include <cstdint>

#include <QTest>

namespace {
Log s_testLog;
} // namespace

class BaseClientProxy;

namespace {

class GrabEchoTestHost : public deskflow::clipboard::NullClipboardHost
{
public:
  GrabEchoTestHost()
      : m_primary(reinterpret_cast<BaseClientProxy *>(uintptr_t{0x1001})),
        m_remote(reinterpret_cast<BaseClientProxy *>(uintptr_t{0x1002}))
  {
  }

  BaseClientProxy *primaryClientProxy() override { return m_primary; }
  bool knowsClient(const BaseClientProxy *client) const override
  {
    return client == m_primary || client == m_remote;
  }
  std::string clientName(const BaseClientProxy *client) const override
  {
    if (client == m_primary) {
      return "primary";
    }
    if (client == m_remote) {
      return "remotePeer";
    }
    return {};
  }
  std::string primaryClientName() const override { return "primary"; }

  BaseClientProxy *remoteClient() const { return m_remote; }

private:
  BaseClientProxy *const m_primary;
  BaseClientProxy *const m_remote;
};

} // namespace

class ClipboardCtDomainTests : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void initTestCase();
  void transferGate_pendingOverridesAndContinues();
  void sequenceSource_monotonicAndRejectStale();
  void changeNotifier_coalescesSameSeqWithinWindow();
  void echoPolicy_suppressesWithinWindowAfterRemoteWrite();
  void orchestrator_echoGate_suppressesPrimaryNotRemote();
};

void ClipboardCtDomainTests::initTestCase()
{
  QVERIFY(Log::getInstance() != nullptr);
}

void ClipboardCtDomainTests::transferGate_pendingOverridesAndContinues()
{
  deskflow::clipboard::ClipboardTransferGate gate;
  QVERIFY(gate.requestSend(0, 1, "first").has_value());
  QVERIFY(gate.inFlight(0));
  QVERIFY(!gate.requestSend(0, 2, "second").has_value());
  QVERIFY(gate.hasPending(0));
  const auto next = gate.onSendFinished(0);
  QVERIFY(next.has_value());
  QCOMPARE(next->seq, 2u);
  QCOMPARE(next->payload, "second");
}

void ClipboardCtDomainTests::sequenceSource_monotonicAndRejectStale()
{
  deskflow::clipboard::ClipboardSequenceSource src;
  deskflow::clipboard::ClipboardSequenceValidator val;
  QCOMPARE(src.next(0), 1u);
  QCOMPARE(src.next(0), 2u);
  QVERIFY(val.accept(0, 1));
  QVERIFY(val.accept(0, 2));
  QVERIFY(!val.accept(0, 2));
  QVERIFY(!val.accept(0, 1));
}

void ClipboardCtDomainTests::changeNotifier_coalescesSameSeqWithinWindow()
{
  int64_t now = 1000;
  deskflow::clipboard::ClipboardChangeNotifier notifier(
      200, [&now]() { return now; }
  );
  QVERIFY(notifier.shouldNotify(0, 5));
  QVERIFY(!notifier.shouldNotify(0, 5));
  now += 201;
  QVERIFY(notifier.shouldNotify(0, 5));
}

void ClipboardCtDomainTests::echoPolicy_suppressesWithinWindowAfterRemoteWrite()
{
  int64_t now = 5000;
  deskflow::clipboard::TimeWindowEchoPolicy policy(
      500, [&now]() { return now; }
  );
  policy.noteRemoteWrite(0, 10);
  QVERIFY(policy.shouldSuppressGrab(0));
  now += 600;
  QVERIFY(!policy.shouldSuppressGrab(0));
  policy.noteLocalGrab(0);
  policy.noteRemoteWrite(0, 11);
  policy.noteLocalGrab(0);
  QVERIFY(!policy.shouldSuppressGrab(0));
}

void ClipboardCtDomainTests::orchestrator_echoGate_suppressesPrimaryNotRemote()
{
  GrabEchoTestHost host;
  deskflow::clipboard::CapabilityRegistry registry;
  deskflow::clipboard::ClipboardOrchestrator orchestrator(registry, host);

  host.clipboardEchoPolicy().noteRemoteWrite(0, 1);
  QVERIFY(host.clipboardEchoPolicy().shouldSuppressGrab(0));

  QVERIFY(!orchestrator.onClipboardGrabbed(host.primaryClientProxy(), 0, 2));
  QVERIFY(orchestrator.onClipboardGrabbed(host.remoteClient(), 0, 10));
}

QTEST_MAIN(ClipboardCtDomainTests)
#include "ClipboardCtDomainTests.moc"