/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/clipboard/FilePromiseSyncFetchAdapter.h"

#include "base/Event.h"
#include "base/EventTypes.h"
#include "base/IEventQueue.h"

namespace deskflow::clipboard {

namespace {

struct DeferredFileFetchData {
  std::function<std::vector<std::string>(int)> syncFetch;
  int itemIndex = -1;
  IFilePromiseProvider::FetchDone done;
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
    auto *data = new DeferredFileFetchData{m_syncFetch, itemIndex, std::move(done)};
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
  if (data == nullptr || !data->done) {
    return;
  }
  std::vector<std::string> paths;
  if (data->syncFetch) {
    paths = data->syncFetch(data->itemIndex);
  }
  data->done(!paths.empty(), std::move(paths));
}

} // namespace deskflow::clipboard