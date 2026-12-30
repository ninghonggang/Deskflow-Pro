/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/clipboard/IClipboardAsyncFileFetchPort.h"

#include "deskflow/clipboard/FilePromiseSyncFetchAdapter.h"

namespace deskflow::clipboard {

std::shared_ptr<IFilePromiseProvider> EventThreadClipboardAsyncFileFetchPort::wrapForEventThread(
    IEventQueue *eventQueue, void *eventTarget,
    std::function<void(int itemIndex, IFilePromiseProvider::FetchDone done)> asyncBegin
)
{
  return filePromiseProviderOnEventThread(eventQueue, eventTarget, std::move(asyncBegin));
}

IClipboardAsyncFileFetchPort &clipboardAsyncFileFetchPort()
{
  static EventThreadClipboardAsyncFileFetchPort port;
  return port;
}

} // namespace deskflow::clipboard