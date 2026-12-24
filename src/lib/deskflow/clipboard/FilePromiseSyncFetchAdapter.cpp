/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/clipboard/FilePromiseSyncFetchAdapter.h"

#include "base/Event.h"
#include "base/EventTypes.h"
#include "base/IEventQueue.h"

#include <utility>
#include <vector>

namespace deskflow::clipboard {

namespace {

class DeferredFileFetchData final : public EventData
{
public:
  std::function<void(int, IFilePromiseProvider::FetchDone)> asyncBegin;
  int itemIndex = -1;
  IFilePromiseProvider::FetchDone done;
};

class EventThreadFilePromiseProvider final : public IFilePromiseProvider
{
public:
  EventThreadFilePromiseProvider(
      IEventQueue *eventQueue, void *eventTarget, std::function<void(int, FetchDone)> asyncBegin
  )
      : m_eventQueue(eventQueue), m_eventTarget(eventTarget), m_asyncBegin(std::move(asyncBegin))
  {
  }

  void fetchAsync(int itemIndex, FetchDone done) override
  {
    auto *data = new DeferredFileFetchData();
    data->asyncBegin = m_asyncBegin;
    data->itemIndex = itemIndex;
    data->done = std::move(done);
    m_eventQueue->addEvent(Event(EventTypes::ClipboardDeferredFileFetch, m_eventTarget, data));
  }

private:
  IEventQueue *m_eventQueue;
  void *m_eventTarget;
  std::function<void(int, FetchDone)> m_asyncBegin;
};

} // namespace

std::shared_ptr<IFilePromiseProvider> filePromiseProviderOnEventThread(
    IEventQueue *eventQueue,
    void *eventTarget,
    std::function<void(int itemIndex, IFilePromiseProvider::FetchDone done)> asyncBegin
)
{
  return std::make_shared<EventThreadFilePromiseProvider>(eventQueue, eventTarget, std::move(asyncBegin));
}

void dispatchClipboardDeferredFileFetch(Event &event)
{
  auto *data = dynamic_cast<DeferredFileFetchData *>(event.getDataObject());
  if (data == nullptr || !data->done) {
    return;
  }
  if (data->asyncBegin) {
    data->asyncBegin(data->itemIndex, std::move(data->done));
  }
}

} // namespace deskflow::clipboard