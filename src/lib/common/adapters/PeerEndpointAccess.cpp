/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "common/adapters/PeerEndpointAccess.h"

#include "common/adapters/QtLocalAddressProbe.h"
#include "common/adapters/SettingsPeerEndpointStore.h"
#include "deskflow/pairing/PeerEndpointService.h"

namespace deskflow::common::adapters {

deskflow::pairing::PeerEndpointService &peerEndpointService()
{
  static const QtLocalAddressProbe kProbe;
  static deskflow::pairing::PeerEndpointService kService(peerEndpointStore(), kProbe);
  return kService;
}

} // namespace deskflow::common::adapters