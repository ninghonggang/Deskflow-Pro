/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/clipboard/FilePromiseSyncFetchAdapter.h"

#include "base/Event.h"
#include "base/EventTypes.h"
#include "base/IEventQueue.h"

#include <thread>
#include <utility>
#include <vector>

namespace deskflow::clipboard {

namespace {

struct DeferredFileFetchData {
  IEventQueue *eventQueue = nullptr;
  void *eventTarget = nullptr;
  std::function<std::vector<std::string>(int)> syncFetch;
  int itemIndex = -1;
  IFilePromiseProvider::FetchDone done;
};

struct DeferredFileFetchCompleteData {
  IFilePromiseProvider::FetchDone done;
  bool ok = false;
  std::vector<std::string> paths;
};

class EventThreadFilePromiseProvider final : public IFilePromiseProvider
{
public:
  EventThreadFilePromiseProvider(
      IEventQueue *eventQueue, void *eventTarget, std::function<std::vector<std::string>(int)> syncFetch
  )
      : m_eventQueue(eventQueue), m_eventTarget(eventTarget), m_syncFetch(std::move(syncFetch))
  {
  }

  void fetchAsync(int itemIndex, FetchDone done) override
  {
    auto *data = new DeferredFileFetchData{
        m_eventQueue, m_eventTarget, m_syncFetch, itemIndex, std::move(done)
    };
    m_eventQueue->addEvent(Event(EventTypes::ClipboardDeferredFileFetch, m_eventTarget, data));
  }

private:
  IEventQueue *m_eventQueue;
  void *m_eventTarget;
  std::function<std::vector<std::string>(int)> m_syncFetch;
};

} // namespace

std::shared_ptr<IFilePromiseProvider> filePromiseProviderOnEventThread(
    IEventQueue *eventQueue, void *eventTarget, std::function<std::vector<std::string>(int itemIndex)> syncFetch
)
{
  return std::make_shared<EventThreadFilePromiseProvider>(eventQueue, eventTarget, std::move(syncFetch));
}

void dispatchClipboardDeferredFileFetch(const Event &event)
{
  const auto *data = static_cast<const DeferredFileFetchData *>(event.getData());
  if (data == nullptr || !data->done || data->eventQueue == nullptr) {
    return;
  }
  IEventQueue *queue = data->eventQueue;
  void *target = data->eventTarget;
  auto syncFetch = data->syncFetch;
  const int itemIndex = data->itemIndex;
  auto done = data->done;

  std::thread([queue, target, syncFetch = std::move(syncFetch), itemIndex, done = std::move(done)]() mutable {
    std::vector<std::string> paths;
    if (syncFetch) {
      paths = syncFetch(itemIndex);
    }
    auto *complete = new DeferredFileFetchCompleteData{std::move(done), !paths.empty(), std::move(paths)};
    queue->addEvent(Event(EventTypes::ClipboardDeferredFileFetchComplete, target, complete));
  }).detach();
}

void dispatchClipboardDeferredFileFetchComplete(const Event &event)
{
  const auto *data = static_cast<const DeferredFileFetchCompleteData *>(event.getData());
  if (data == nullptr || !data->done) {
    return;
  }
  data->done(data->ok, data->paths);
}

} // namespace deskflow::clipboard