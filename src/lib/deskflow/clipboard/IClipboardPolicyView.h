/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include <cstddef>

namespace deskflow::clipboard {

class IClipboardEchoPolicy;

class IClipboardPolicyView
{
public:
  virtual ~IClipboardPolicyView() = default;
  virtual bool clipboardEnabled() const = 0;
  virtual size_t maximumClipboardSizeKb() const = 0;
  virtual bool fileClipPortSupportsPromise() const = 0;
  virtual IClipboardEchoPolicy &clipboardEchoPolicy() = 0;
  [[nodiscard]] virtual const IClipboardEchoPolicy &clipboardEchoPolicy() const = 0;
};

} // namespace deskflow::clipboard