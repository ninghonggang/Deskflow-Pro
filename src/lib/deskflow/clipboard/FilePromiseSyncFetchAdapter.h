/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 *
 * Bridges legacy blocking pull logic into IFilePromiseProvider by running the
 * blocking work on the deskflow event thread (not in tap/WM_RENDERFORMAT callers).
 */

#pragma once

#include "deskflow/clipboard/IFilePromiseProvider.h"

#include <functional>
#include <memory>
#include <vector>

class Event;
class IEventQueue;

namespace deskflow::clipboard {

[[nodiscard]] std::shared_ptr<IFilePromiseProvider> filePromiseProviderOnEventThread(
    IEventQueue *eventQueue, void *eventTarget, std::function<std::vector<std::string>(int itemIndex)> syncFetch
);

void dispatchClipboardDeferredFileFetch(const Event &event);

void dispatchClipboardDeferredFileFetchComplete(const Event &event);

} // namespace deskflow::clipboard