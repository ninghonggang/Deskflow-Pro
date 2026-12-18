/*
 * Deskflow-Pro — MB-C unit tests
 */

#include "base/Log.h"
#include "deskflow/connection/Barrier19PeerHandshake.h"
#include "deskflow/connection/PeerHandshakeTypes.h"

#include <QTest>

#include "io/IStream.h"

namespace {

class EmptyStream : public deskflow::IStream
{
public:
  void close() override {}
  uint32_t read(void *, uint32_t) override
  {
    return 0;
  }
  void write(const void *, uint32_t) override {}
  void flush() override {}
  void shutdownInput() override {}
  void shutdownOutput() override {}
  [[nodiscard]] bool isReady() const override
  {
    return false;
  }
  [[nodiscard]] uint32_t getSize() const override
  {
    return 0;
  }
  void *getEventTarget() const override
  {
    return const_cast<EmptyStream *>(this);
  }
};

} // namespace

class Barrier19PeerHandshakeTests : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void initTestCase();
  void minorBelowNineCompletesImmediately();
  void awaitsCatalogWhenStreamNotReady();
  void secondCallCompletesWhenStillEmpty();

private:
  Log m_log;
};

void Barrier19PeerHandshakeTests::initTestCase()
{
  m_log.setFilter(LogLevel::Level::Debug);
}

void Barrier19PeerHandshakeTests::minorBelowNineCompletesImmediately()
{
  deskflow::connection::Barrier19PeerHandshake handshake;
  EmptyStream stream;
  const auto step = handshake.consumeServerSideExtensions(&stream, 8, "peer");
  QCOMPARE(step, deskflow::connection::PeerHandshakeStep::Complete);
  QVERIFY(handshake.lastResult().meshHostStableId.isEmpty());
}

void Barrier19PeerHandshakeTests::awaitsCatalogWhenStreamNotReady()
{
  deskflow::connection::Barrier19PeerHandshake handshake;
  EmptyStream stream;
  const auto step = handshake.consumeServerSideExtensions(&stream, 9, "peer");
  QCOMPARE(step, deskflow::connection::PeerHandshakeStep::AwaitMoreData);
  QVERIFY(handshake.awaitingCatalogRetry());
}

void Barrier19PeerHandshakeTests::secondCallCompletesWhenStillEmpty()
{
  deskflow::connection::Barrier19PeerHandshake handshake;
  EmptyStream stream;
  (void)handshake.consumeServerSideExtensions(&stream, 9, "peer");
  handshake.setAwaitingCatalogRetry(true);
  const auto step = handshake.consumeServerSideExtensions(&stream, 9, "peer");
  QCOMPARE(step, deskflow::connection::PeerHandshakeStep::Complete);
}

QTEST_MAIN(Barrier19PeerHandshakeTests)
#include "Barrier19PeerHandshakeTests.moc"