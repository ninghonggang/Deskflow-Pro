/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include <cstdint>

namespace deskflow::input {

//! Where a primary-side input event originated (mesh D-01 arbitration).
enum class InputOrigin : uint8_t
{
  //! User hardware on this machine (not synthesized by Deskflow).
  LocalPhysical = 0,
  //! This core is executing a peer's input via fakeInput* injection.
  RelayExecution = 1,
  //! Mesh-outbound injection echoed back through low-level hooks (drop).
  OutboundEcho = 2,
};

inline bool isLocalPhysical(InputOrigin origin)
{
  return origin == InputOrigin::LocalPhysical;
}

inline bool isRelayExecution(InputOrigin origin)
{
  return origin == InputOrigin::RelayExecution;
}

inline bool isOutboundEcho(InputOrigin origin)
{
  return origin == InputOrigin::OutboundEcho;
}

inline InputOrigin inputOriginFromInjection(const bool fromInjected, const bool relayExecution)
{
  if (!fromInjected) {
    return InputOrigin::LocalPhysical;
  }
  return relayExecution ? InputOrigin::RelayExecution : InputOrigin::OutboundEcho;
}

} // namespace deskflow::input