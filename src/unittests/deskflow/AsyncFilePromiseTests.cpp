/*
 * Deskflow-Pro
 */

#include "deskflow/clipboard/FilePromiseSyncFetchAdapter.h"

#include "arch/Arch.h"
#include "base/Event.h"
#include "base/EventQueue.h"
#include "base/EventTypes.h"
#include "base/Log.h"

#include <QtTest/QtTest>

#include <atomic>
#include <chrono>
#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace {

void runEventLoopUntil(EventQueue &queue, const std::function<bool()> &predicate)
{
  std::thread loopThread([&] { queue.loop(); });
  const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(3);
  while (!predicate() && std::chrono::steady_clock::now() < deadline) {
    std::this_thread::sleep_for(std::chrono::milliseconds(1));
  }
  queue.addEvent(Event(EventTypes::Quit));
  loopThread.join();
}

} // namespace

class AsyncFilePromiseTests : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void initTestCase();
  void fetchAsync_dispatchesOnEventThread();
  void multipleItemIndices_independentCallbacks();
  void providerDestroyed_beforeFetch_noCrash();

private:
  Arch m_arch;
  Log m_log;
};

void AsyncFilePromiseTests::initTestCase()
{
  m_arch.init();
}

void AsyncFilePromiseTests::fetchAsync_dispatchesOnEventThread()
{
  EventQueue queue;
  char target = 0;
  queue.addHandler(EventTypes::ClipboardDeferredFileFetch, &target, [](const Event &event) {
    deskflow::clipboard::dispatchClipboardDeferredFileFetch(const_cast<Event &>(event));
  });

  std::atomic<int> seenIndex{-1};
  const auto provider = deskflow::clipboard::filePromiseProviderOnEventThread(
      &queue, &target,
      [&](int itemIndex, deskflow::clipboard::IFilePromiseProvider::FetchDone done) {
        seenIndex = itemIndex;
        if (done) {
          done(true, {"/tmp/example"});
        }
      }
  );

  struct FetchResult {
    std::atomic<bool> completed{false};
    bool ok = false;
    std::string firstPath;
  };
  auto result = std::make_shared<FetchResult>();

  std::thread poster([&] {
    provider->fetchAsync(2, [result](bool ok, const std::vector<std::string> &paths) {
      result->ok = ok;
      if (!paths.empty()) {
        result->firstPath = paths.front();
      }
      result->completed = true;
    });
  });

  runEventLoopUntil(queue, [&] { return result->completed.load(); });
  poster.join();

  QCOMPARE(seenIndex.load(), 2);
  QVERIFY(result->ok);
  QCOMPARE(result->firstPath, std::string("/tmp/example"));
}

void AsyncFilePromiseTests::multipleItemIndices_independentCallbacks()
{
  EventQueue queue;
  char target = 0;
  queue.addHandler(EventTypes::ClipboardDeferredFileFetch, &target, [](const Event &event) {
    deskflow::clipboard::dispatchClipboardDeferredFileFetch(const_cast<Event &>(event));
  });

  const auto provider = deskflow::clipboard::filePromiseProviderOnEventThread(
      &queue, &target,
      [&](int itemIndex, deskflow::clipboard::IFilePromiseProvider::FetchDone done) {
        if (done) {
          done(true, {std::to_string(itemIndex)});
        }
      }
  );

  struct BatchResult {
    std::atomic<int> counter{0};
    std::vector<std::string> paths;
    std::mutex mutex;
  };
  auto batch = std::make_shared<BatchResult>();

  std::thread poster([&] {
    for (int i = 0; i < 3; ++i) {
      provider->fetchAsync(i, [i, batch](bool ok, const std::vector<std::string> &paths) {
        if (ok && !paths.empty()) {
          std::scoped_lock lock(batch->mutex);
          batch->paths.push_back(paths.front());
        }
        ++batch->counter;
      });
    }
  });

  runEventLoopUntil(queue, [&] { return batch->counter.load() == 3; });
  poster.join();

  QCOMPARE(batch->counter.load(), 3);
  QCOMPARE(batch->paths.size(), size_t(3));
  QCOMPARE(batch->paths[0], std::string("0"));
  QCOMPARE(batch->paths[1], std::string("1"));
  QCOMPARE(batch->paths[2], std::string("2"));
}

void AsyncFilePromiseTests::providerDestroyed_beforeFetch_noCrash()
{
  EventQueue queue;
  char target = 0;
  queue.addHandler(EventTypes::ClipboardDeferredFileFetch, &target, [](const Event &event) {
    deskflow::clipboard::dispatchClipboardDeferredFileFetch(const_cast<Event &>(event));
  });

  std::shared_ptr<deskflow::clipboard::IFilePromiseProvider> provider;
  provider = deskflow::clipboard::filePromiseProviderOnEventThread(
      &queue, &target, [](int, deskflow::clipboard::IFilePromiseProvider::FetchDone done) {
        if (done) {
          done(false, {});
        }
      }
  );
  provider.reset();
  runEventLoopUntil(queue, [] { return true; });
  QVERIFY(true);
}

QTEST_MAIN(AsyncFilePromiseTests)
#include "AsyncFilePromiseTests.moc"