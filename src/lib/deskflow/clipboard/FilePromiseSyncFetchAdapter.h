/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 *
 * Posts IFilePromiseProvider::fetchAsync work onto the deskflow event thread (non-blocking).
 */

#pragma once

#include "deskflow/clipboard/IFilePromiseProvider.h"

#include <functional>
#include <memory>

class Event;
class IEventQueue;

namespace deskflow::clipboard {

[[nodiscard]] std::shared_ptr<IFilePromiseProvider> filePromiseProviderOnEventThread(
    IEventQueue *eventQueue, void *eventTarget, std::function<void(int itemIndex, IFilePromiseProvider::FetchDone done)> asyncBegin
);

void dispatchClipboardDeferredFileFetch(Event &event);

} // namespace deskflow::clipboard