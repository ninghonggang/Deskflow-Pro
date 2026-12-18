/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "platform/OSXClipboardFileAdapter.h"

#include "base/Log.h"
#include "deskflow/IPlatformComputer.h"
#include "deskflow/clipboard/NullClipboardFilePort.h"
#include "platform/OSXComputer.h"

#include <AppKit/NSPasteboard.h>
#include <dispatch/dispatch.h>

namespace deskflow::clipboard {

struct OSXClipboardFileAdapter::PromiseContext
{
  IClipboardFilePort::FilePromiseFetch fetch;
  std::vector<std::string> itemNames;
  OSXClipboardFileAdapter *adapter = nullptr;
};

OSXClipboardFileAdapter::PromiseContext *OSXClipboardFileAdapter::s_promiseContext = nullptr;

namespace {

int64_t currentPasteboardChangeCount()
{
  return static_cast<int64_t>([[NSPasteboard generalPasteboard] changeCount]);
}

} // namespace

OSXClipboardFileAdapter::OSXClipboardFileAdapter(OSXComputer *owner) : m_owner(owner)
{
}

const char *OSXClipboardFileAdapter::phaseName(Phase phase)
{
  switch (phase) {
  case Phase::Normal:
    return "Normal";
  case Phase::AwaitingRemotePaste:
    return "AwaitingRemotePaste";
  case Phase::IgnoringOwnPasteboardWrite:
    return "IgnoringOwnPasteboardWrite";
  }
  return "?";
}

bool OSXClipboardFileAdapter::getFilePaths(ClipboardID id, std::vector<std::string> &paths) const
{
  if (!m_pathProvider) {
    return false;
  }
  paths = m_pathProvider(id);
  return !paths.empty();
}

bool OSXClipboardFileAdapter::setFilePromise(const std::vector<std::string> &itemNames, FilePromiseFetch fetch)
{
  auto *context = new PromiseContext{std::move(fetch), itemNames, this};
  dispatch_async(dispatch_get_main_queue(), ^{
    @autoreleasepool {
      if (s_promiseContext != nullptr) {
        delete s_promiseContext;
        s_promiseContext = nullptr;
      }
      s_promiseContext = context;
      context->adapter->m_remoteOfferBaselineChangeCount = currentPasteboardChangeCount();
      context->adapter->m_phase = Phase::AwaitingRemotePaste;
      LOG_INFO(
          "file clip: phase → AwaitingRemotePaste (%zu remote file(s), pasteboard changeCount=%lld; use ⌘V — "
          "not modifying pasteboard)",
          context->itemNames.size(), static_cast<long long>(context->adapter->m_remoteOfferBaselineChangeCount)
      );
    }
  });
  LOG_DEBUG("file promise: scheduled offer with %zu item(s)", itemNames.size());
  return true;
}

void OSXClipboardFileAdapter::clearFilePromise()
{
  dispatch_async(dispatch_get_main_queue(), ^{
    @autoreleasepool {
      resetRemoteOfferState();
      LOG_DEBUG("file clip: phase → Normal (clearFilePromise)");
    }
  });
}

void OSXClipboardFileAdapter::markOwnPasteboardWriteCompleted()
{
  m_phase = Phase::IgnoringOwnPasteboardWrite;
  m_ownWriteChangeCount = currentPasteboardChangeCount();
  m_ignoreClipboardChangeCount = 12;
}

void OSXClipboardFileAdapter::resetRemoteOfferState()
{
  if (s_promiseContext != nullptr && s_promiseContext->adapter == this) {
    delete s_promiseContext;
    s_promiseContext = nullptr;
  }
  m_phase = Phase::Normal;
  m_remoteOfferBaselineChangeCount = 0;
}

bool OSXClipboardFileAdapter::advancePollPhase(int64_t changeCount)
{
  LOG_VERBOSE(
      "file clip: poll phase=%s changeCount=%lld remoteBaseline=%lld ownWrite=%lld", phaseName(m_phase),
      static_cast<long long>(changeCount), static_cast<long long>(m_remoteOfferBaselineChangeCount),
      static_cast<long long>(m_ownWriteChangeCount)
  );

  if (m_phase == Phase::AwaitingRemotePaste) {
    if (changeCount == m_remoteOfferBaselineChangeCount) {
      return false;
    }
    LOG_INFO(
        "file clip: phase AwaitingRemotePaste → Normal (user changed pasteboard %lld→%lld, local copy wins)",
        static_cast<long long>(m_remoteOfferBaselineChangeCount), static_cast<long long>(changeCount)
    );
    resetRemoteOfferState();
  }

  if (m_phase == Phase::IgnoringOwnPasteboardWrite) {
    if (changeCount != m_ownWriteChangeCount) {
      LOG_DEBUG("file clip: phase IgnoringOwnPasteboardWrite → Normal (pasteboard changed after our fulfill write)");
      m_phase = Phase::Normal;
      m_ignoreClipboardChangeCount = 0;
    } else if (m_ignoreClipboardChangeCount > 0) {
      --m_ignoreClipboardChangeCount;
      LOG_DEBUG("file clip: ignoring poll after our own pasteboard write (%d left)", m_ignoreClipboardChangeCount);
      return false;
    } else {
      m_phase = Phase::Normal;
    }
  } else if (m_ignoreClipboardChangeCount > 0) {
    --m_ignoreClipboardChangeCount;
    LOG_DEBUG("file clip: ignoring stale own-write counter (%d left)", m_ignoreClipboardChangeCount);
    return false;
  }
  return true;
}

bool OSXClipboardFileAdapter::hasPendingPasteOffer()
{
  return s_promiseContext != nullptr;
}

bool OSXClipboardFileAdapter::fulfillPendingPasteForEventTap()
{
  if (s_promiseContext == nullptr || !s_promiseContext->fetch) {
    return false;
  }
  PromiseContext *const context = s_promiseContext;
  const size_t itemCount = std::max<size_t>(context->itemNames.size(), 1);

  NSMutableArray<NSURL *> *urls = [NSMutableArray array];
  for (size_t i = 0; i < itemCount; ++i) {
    const auto paths = context->fetch(static_cast<int>(i));
    if (paths.empty()) {
      LOG_WARN("file promise: paste fetch returned no paths (item %zu)", i);
      return false;
    }
    for (const auto &path : paths) {
      NSString *nsPath = [NSString stringWithUTF8String:path.c_str()];
      if (nsPath == nil) {
        continue;
      }
      NSURL *url = [NSURL fileURLWithPath:nsPath];
      if (url != nil) {
        [urls addObject:url];
      }
    }
  }
  if (urls.count == 0) {
    return false;
  }
  NSPasteboard *pb = [NSPasteboard generalPasteboard];
  [pb clearContents];
  const BOOL ok = [pb writeObjects:urls];
  if (context->adapter != nullptr) {
    context->adapter->markOwnPasteboardWriteCompleted();
  }
  LOG_INFO(
      "file promise: fulfilled paste with %lu file URL(s) ok=%d", static_cast<unsigned long>(urls.count), ok ? 1 : 0
  );
  delete s_promiseContext;
  s_promiseContext = nullptr;
  return ok;
}

std::unique_ptr<IClipboardFilePort> createOSXClipboardFilePort(IPlatformComputer *computer)
{
  auto *osxComputer = dynamic_cast<OSXComputer *>(computer);
  if (osxComputer == nullptr) {
    return std::make_unique<NullClipboardFilePort>();
  }
  auto port = std::make_unique<OSXClipboardFileAdapter>(osxComputer);
  osxComputer->attachFileClipAdapter(port.get());
  return port;
}

} // namespace deskflow::clipboard