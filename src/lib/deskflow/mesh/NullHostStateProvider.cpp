/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/mesh/NullHostStateProvider.h"

namespace deskflow::mesh {

bool NullHostStateProvider::isDarkThemeActive() const
{
  return false;
}

bool NullHostStateProvider::isScreensaverActive() const
{
  return false;
}

bool NullHostStateProvider::acceptsRemoteInput() const
{
  return true;
}

IHostStateProvider &defaultHostStateProvider()
{
  static NullHostStateProvider provider;
  return provider;
}

} // namespace deskflow::mesh