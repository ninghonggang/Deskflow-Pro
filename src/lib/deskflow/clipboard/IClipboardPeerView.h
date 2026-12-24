/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include <string>

class BaseClientProxy;

namespace deskflow::clipboard {

class IClipboardPeerView
{
public:
  virtual ~IClipboardPeerView() = default;
  virtual BaseClientProxy *primaryClientProxy() = 0;
  virtual std::string primaryClientName() const = 0;
  virtual BaseClientProxy *activeClient() = 0;
  virtual std::string clientName(const BaseClientProxy *client) const = 0;
  virtual bool clientFileClipboardSupported(const BaseClientProxy *client) const = 0;
  virtual bool knowsClient(const BaseClientProxy *client) const = 0;
  virtual BaseClientProxy *findClientByName(const std::string &name) = 0;
};

} // namespace deskflow::clipboard