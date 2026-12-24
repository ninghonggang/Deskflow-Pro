/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "usecases/MeshPeerRediscoveryPolicy.h"

namespace deskflow::gui::usecases {

bool shouldLaunchOutboundToPeer(bool tcpPortReachable)
{
  return tcpPortReachable;
}

bool preferBroadcastBeforeDirectedHints(bool stalePeerReachability)
{
  return stalePeerReachability;
}

} // namespace deskflow::gui::usecases