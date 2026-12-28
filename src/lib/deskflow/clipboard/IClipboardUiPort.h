/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/ClipboardTypes.h"

#include <QString>

class BaseClientProxy;

namespace deskflow::clipboard {

class IClipboardUiPort
{
public:
  virtual ~IClipboardUiPort() = default;
  virtual void sendIpc(const QString &tag, const QString &payload = QString()) = 0;
  virtual void notifyClipboardFailed(const QString &peer, const char *direction, const char *reason) = 0;
  virtual void sendClipboardProgress(const QString &phase, qint64 done, qint64 total, const QString &peer) = 0;
  //! Startup / reconnect / stale-primary recovery: mirror OS + push all text/image/file lanes.
  virtual void syncClipboardsToActive() = 0;
  //! File-offer install only (does not push text/image lanes).
  virtual void syncFileOfferLanesToActive() = 0;
  virtual void markAllClipboardsDirtyExceptPrimary(ClipboardID id) = 0;
  virtual void markClipboardDirtyExceptSender(const BaseClientProxy *sender, ClipboardID id) = 0;
};

} // namespace deskflow::clipboard