/*
 * Deskflow-Pro — kMsgDHostState wire helpers (W-03)
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

namespace deskflow {
class IStream;
}

namespace deskflow::mesh {

/** Bit 0 screensaver, bit 1 locked, bit 2 accepts remote input. */
struct HostStateWireFlags
{
  bool screensaver = false;
  bool locked = false;
  bool acceptsRemoteInput = true;
};

class HostStateBroadcast
{
public:
  static void writeState(deskflow::IStream *stream, const HostStateWireFlags &flags);
  [[nodiscard]] static bool readState(deskflow::IStream *stream, HostStateWireFlags &flagsOut);

  [[nodiscard]] static HostStateWireFlags currentLocalFlags();
};

} // namespace deskflow::mesh