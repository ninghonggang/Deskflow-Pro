/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/KeyTypes.h"

#include <QtGlobal>

namespace deskflow::input {

struct ServerBootstrapOptions {
  KeyID meshPanicKeyId = 0;
  int meshPanicPressCount = 0;
  int meshPanicWindowMs = 0;
  quint16 coreServicePort = 0;
  bool switchBlockFullscreen = false;
  bool switchBlockMaximized = false;
};

[[nodiscard]] ServerBootstrapOptions loadServerBootstrapOptions();

} // namespace deskflow::input