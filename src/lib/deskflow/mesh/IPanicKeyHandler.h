/*
 * Deskflow-Pro — emergency disconnect / panic key port (M4)
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

namespace deskflow::mesh {

class IPanicKeyHandler
{
public:
  virtual ~IPanicKeyHandler() = default;
  /** @return true if panic was handled (e.g. disconnect all peers). */
  virtual bool onPanicKeyPressed() = 0;
};

} // namespace deskflow::mesh