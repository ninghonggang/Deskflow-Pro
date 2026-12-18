/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/mesh/HostStateBroadcast.h"

#include "deskflow/mesh/IHostStateProvider.h"
#include "deskflow/mesh/MeshHostStateRegistry.h"
#include "deskflow/mesh/NullHostStateProvider.h"
#include "deskflow/ProtocolTypes.h"
#include "deskflow/ProtocolUtil.h"

namespace deskflow::mesh {

HostStateWireFlags HostStateBroadcast::currentLocalFlags()
{
  const IHostStateProvider &host = defaultHostStateProvider();
  HostStateWireFlags flags;
  flags.screensaver = host.isScreensaverActive();
  flags.locked = MeshHostStateRegistry::inputLocked();
  flags.acceptsRemoteInput = host.acceptsRemoteInput();
  return flags;
}

void HostStateBroadcast::writeState(deskflow::IStream *stream, const HostStateWireFlags &flags)
{
  if (stream == nullptr) {
    return;
  }
  uint8_t wire = 0;
  if (flags.screensaver) {
    wire |= 0x01;
  }
  if (flags.locked) {
    wire |= 0x02;
  }
  if (flags.acceptsRemoteInput) {
    wire |= 0x04;
  }
  ProtocolUtil::writef(stream, kMsgDHostState, wire);
}

bool HostStateBroadcast::readState(deskflow::IStream *stream, HostStateWireFlags &flagsOut)
{
  if (stream == nullptr) {
    return false;
  }
  uint8_t wire = 0;
  if (!ProtocolUtil::readf(stream, kMsgDHostState, &wire)) {
    return false;
  }
  flagsOut.screensaver = (wire & 0x01) != 0;
  flagsOut.locked = (wire & 0x02) != 0;
  flagsOut.acceptsRemoteInput = (wire & 0x04) != 0;
  return true;
}

} // namespace deskflow::mesh