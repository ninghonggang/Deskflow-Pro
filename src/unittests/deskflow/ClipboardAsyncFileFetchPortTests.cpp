/*
 * Deskflow-Pro — X-2 fake adapter pattern for clipboard async fetch port
 */

#include "deskflow/clipboard/IClipboardAsyncFileFetchPort.h"
#include "deskflow/clipboard/IFilePromiseProvider.h"

#include <QtTest>

#include <atomic>

class FakeClipboardAsyncFileFetchPort final : public deskflow::clipboard::IClipboardAsyncFileFetchPort
{
public:
  [[nodiscard]] std::shared_ptr<deskflow::clipboard::IFilePromiseProvider> wrapForEventThread(
      IEventQueue *, void *,
      std::function<void(int, deskflow::clipboard::IFilePromiseProvider::FetchDone)> asyncBegin
  ) override
  {
    m_wrapCount++;
    m_lastBegin = std::move(asyncBegin);
    return m_provider;
  }

  std::atomic<int> m_wrapCount{0};
  std::function<void(int, deskflow::clipboard::IFilePromiseProvider::FetchDone)> m_lastBegin;
  std::shared_ptr<deskflow::clipboard::IFilePromiseProvider> m_provider;
};

class NullFilePromise final : public deskflow::clipboard::IFilePromiseProvider
{
public:
  void fetchAsync(int, FetchDone done) override
  {
    done(true, {});
  }
};

class ClipboardAsyncFileFetchPortTests : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void defaultPort_wrapsWithoutNullProvider()
  {
    FakeClipboardAsyncFileFetchPort fake;
    fake.m_provider = std::make_shared<NullFilePromise>();
    QVERIFY(fake.m_provider);
    fake.wrapForEventThread(nullptr, nullptr, [](int, deskflow::clipboard::IFilePromiseProvider::FetchDone) {});
    QCOMPARE(fake.m_wrapCount.load(), 1);
    QVERIFY(fake.m_lastBegin);
  }
};

QTEST_MAIN(ClipboardAsyncFileFetchPortTests)
#include "ClipboardAsyncFileFetchPortTests.moc"