/*
 * Deskflow-Pro — host appearance / saver state port (M4)
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

namespace deskflow::mesh {

class IHostStateProvider
{
public:
  virtual ~IHostStateProvider() = default;
  [[nodiscard]] virtual bool isDarkThemeActive() const = 0;
  [[nodiscard]] virtual bool isScreensaverActive() const = 0;
  /** False when lock/sleep policies should block remote switches and injection. */
  [[nodiscard]] virtual bool acceptsRemoteInput() const = 0;
};

} // namespace deskflow::mesh