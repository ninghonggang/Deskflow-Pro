/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/ClipboardTypes.h"
#include "deskflow/clipboard/IFilePromiseProvider.h"

#include <memory>
#include <string>
#include <vector>

class BaseClientProxy;
class Clipboard;

namespace deskflow::clipboard {

class IPrimaryClipboardPort
{
public:
  virtual ~IPrimaryClipboardPort() = default;
  virtual bool primaryGetClipboard(ClipboardID id, Clipboard *out) = 0;
  virtual bool primaryGetClipboardFilePaths(ClipboardID id, std::vector<std::string> &paths) = 0;
  virtual void primaryMirrorClipboard(ClipboardID id, const Clipboard &data) = 0;
  virtual bool setPrimaryFilePromise(
      const std::vector<std::string> &names, std::shared_ptr<IFilePromiseProvider> provider
  ) = 0;
  virtual void clearPrimaryFilePromise() = 0;
  virtual void resyncPrimaryClipboardAfterGrab(ClipboardID id, uint32_t seqNum) = 0;
  virtual void propagateClipboardGrabOwnership(BaseClientProxy *grabber, ClipboardID id, uint32_t seqNum) = 0;
  virtual bool markPrimaryClipboardStaleIfGrabbedWhileInactive(BaseClientProxy *grabber) = 0;
};

} // namespace deskflow::clipboard