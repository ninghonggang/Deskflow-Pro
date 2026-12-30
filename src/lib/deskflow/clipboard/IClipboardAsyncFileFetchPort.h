/*
 * Deskflow-Pro — MB-CL4 async file promise dispatch (zero blocking waits)
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/clipboard/IFilePromiseProvider.h"

#include <functional>
#include <memory>

class IEventQueue;

namespace deskflow::clipboard {

class IClipboardAsyncFileFetchPort
{
public:
  virtual ~IClipboardAsyncFileFetchPort() = default;

  [[nodiscard]] virtual std::shared_ptr<IFilePromiseProvider> wrapForEventThread(
      IEventQueue *eventQueue, void *eventTarget,
      std::function<void(int itemIndex, IFilePromiseProvider::FetchDone done)> asyncBegin
  ) = 0;
};

class EventThreadClipboardAsyncFileFetchPort final : public IClipboardAsyncFileFetchPort
{
public:
  [[nodiscard]] std::shared_ptr<IFilePromiseProvider> wrapForEventThread(
      IEventQueue *eventQueue, void *eventTarget,
      std::function<void(int itemIndex, IFilePromiseProvider::FetchDone done)> asyncBegin
  ) override;
};

[[nodiscard]] IClipboardAsyncFileFetchPort &clipboardAsyncFileFetchPort();

} // namespace deskflow::clipboard