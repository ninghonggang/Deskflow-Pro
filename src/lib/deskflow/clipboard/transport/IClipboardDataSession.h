/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

namespace deskflow::clipboard::transport {

class IClipboardDataSession
{
public:
  virtual ~IClipboardDataSession() = default;

  [[nodiscard]] virtual bool isReady() const = 0;
};

} // namespace deskflow::clipboard::transport