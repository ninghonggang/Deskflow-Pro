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
  std::shared_ptr<IFilePromiseProvider> provider;
  std::vector<std::string> itemNames;
  OSXClipboardFileAdapter *adapter = nullptr;
};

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

bool OSXClipboardFileAdapter::setFilePromise(
    const std::vector<std::string> &itemNames, std::shared_ptr<IFilePromiseProvider> provider
)
{
  std::vector<std::string> names = itemNames;
  std::shared_ptr<IFilePromiseProvider> providerCopy = std::move(provider);
  OSXClipboardFileAdapter *const self = this;
  dispatch_async(dispatch_get_main_queue(), ^{
    @autoreleasepool {
      self->m_promiseContext = std::make_unique<PromiseContext>();
      self->m_promiseContext->provider = std::move(providerCopy);
      self->m_promiseContext->itemNames = std::move(names);
      self->m_promiseContext->adapter = self;
      self->m_remoteOfferBaselineChangeCount = currentPasteboardChangeCount();
      self->m_phase = Phase::AwaitingRemotePaste;
      LOG_INFO(
          "file clip: phase → AwaitingRemotePaste (%zu remote file(s), pasteboard changeCount=%lld; use ⌘V — "
          "not modifying pasteboard)",
          self->m_promiseContext->itemNames.size(), static_cast<long long>(self->m_remoteOfferBaselineChangeCount)
      );
    }
  });
  LOG_DEBUG("file promise: scheduled offer with %zu item(s)", itemNames.size());
  return true;
}

void OSXClipboardFileAdapter::clearFilePromise()
{
  OSXClipboardFileAdapter *const self = this;
  dispatch_async(dispatch_get_main_queue(), ^{
    @autoreleasepool {
      self->resetRemoteOfferState();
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
  m_promiseContext.reset();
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

bool OSXClipboardFileAdapter::promiseActive() const
{
  return hasPendingPasteOffer();
}

bool OSXClipboardFileAdapter::hasPendingPasteOffer() const
{
  return m_promiseContext != nullptr && m_promiseContext->provider != nullptr;
}

void OSXClipboardFileAdapter::beginFulfillPendingPasteForEventTap(std::function<void(bool ok)> done)
{
  if (m_promiseContext == nullptr || !m_promiseContext->provider) {
    done(false);
    return;
  }
  const size_t itemCount = std::max<size_t>(m_promiseContext->itemNames.size(), 1);
  auto provider = m_promiseContext->provider;
  OSXClipboardFileAdapter *const self = this;
  std::function<void(bool ok)> finish = std::move(done);

  std::function<void(size_t, NSMutableArray<NSURL *> *, bool)> fetchNext;
  fetchNext = [self, provider, itemCount, finish, fetchNext](size_t index, NSMutableArray<NSURL *> *urls, bool okSoFar) {
    if (!okSoFar) {
      finish(false);
      return;
    }
    if (index >= itemCount) {
      dispatch_async(dispatch_get_main_queue(), ^{
        @autoreleasepool {
          const bool hasUrls = urls.count > 0;
          if (!hasUrls) {
            finish(false);
            return;
          }
          NSPasteboard *pb = [NSPasteboard generalPasteboard];
          [pb clearContents];
          const BOOL ok = [pb writeObjects:urls];
          self->markOwnPasteboardWriteCompleted();
          LOG_INFO(
              "file promise: fulfilled paste with %lu file URL(s) ok=%d", static_cast<unsigned long>(urls.count),
              ok ? 1 : 0
          );
          self->m_promiseContext.reset();
          finish(static_cast<bool>(ok));
        }
      });
      return;
    }
    provider->fetchAsync(static_cast<int>(index), [self, index, urls, fetchNext, itemCount](bool ok, std::vector<std::string> paths) {
      if (!ok || paths.empty()) {
        LOG_WARN("file promise: paste fetch returned no paths (item %zu)", index);
        fetchNext(itemCount, urls, false);
        return;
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
      fetchNext(index + 1, urls, true);
    });
  };

  NSMutableArray<NSURL *> *urls = [NSMutableArray array];
  fetchNext(0, urls, true);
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