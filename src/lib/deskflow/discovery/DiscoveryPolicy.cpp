/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/discovery/IDiscoveryPolicy.h"

#include "common/Settings.h"

namespace deskflow::discovery {

bool TlsFingerprintDiscoveryPolicy::meshPeerDiscoveryEnabled() const
{
  return Settings::value(Settings::Security::TlsEnabled).toBool() &&
         Settings::value(Settings::Security::CheckPeers).toBool();
}

const IDiscoveryPolicy &defaultDiscoveryPolicy()
{
  static TlsFingerprintDiscoveryPolicy kPolicy;
  return kPolicy;
}

} // namespace deskflow::discovery