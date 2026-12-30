/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/mesh/IMeshHostStateWirePort.h"

#include "deskflow/mesh/HostStateBroadcast.h"

namespace deskflow::mesh {

void BarrierMeshHostStateWirePort::broadcastHostState(const std::vector<deskflow::IStream *> &streams) const
{
  const auto flags = HostStateBroadcast::currentLocalFlags();
  for (deskflow::IStream *stream : streams) {
    if (stream == nullptr) {
      continue;
    }
    HostStateBroadcast::writeState(stream, flags);
  }
}

const IMeshHostStateWirePort &meshHostStateWirePort()
{
  static const BarrierMeshHostStateWirePort port;
  return port;
}

} // namespace deskflow::mesh