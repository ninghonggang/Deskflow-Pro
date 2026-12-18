/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/mesh/NullHostStateProvider.h"

#include "deskflow/mesh/MeshHostStateRegistry.h"

namespace deskflow::mesh {

bool NullHostStateProvider::isDarkThemeActive() const
{
  return false;
}

bool NullHostStateProvider::isScreensaverActive() const
{
  return MeshHostStateRegistry::screensaverActive();
}

bool NullHostStateProvider::acceptsRemoteInput() const
{
  if (MeshHostStateRegistry::screensaverActive() || MeshHostStateRegistry::inputLocked()) {
    return false;
  }
  return true;
}

IHostStateProvider &defaultHostStateProvider()
{
  static NullHostStateProvider provider;
  return provider;
}

} // namespace deskflow::mesh