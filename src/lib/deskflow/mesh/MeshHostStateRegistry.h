/*
 * Deskflow-Pro — process-wide host input gate (M4 / W-03)
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

namespace deskflow::mesh {

class MeshHostStateRegistry
{
public:
  static void setScreensaverActive(bool active);
  [[nodiscard]] static bool screensaverActive();

  static void setInputLocked(bool locked);
  [[nodiscard]] static bool inputLocked();
};

} // namespace deskflow::mesh