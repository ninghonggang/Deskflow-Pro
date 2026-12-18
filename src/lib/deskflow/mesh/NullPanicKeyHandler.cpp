/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/mesh/NullPanicKeyHandler.h"

namespace deskflow::mesh {

bool NullPanicKeyHandler::onPanicKeyPressed()
{
  return false;
}

} // namespace deskflow::mesh