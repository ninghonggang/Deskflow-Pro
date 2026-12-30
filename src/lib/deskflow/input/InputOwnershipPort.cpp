/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/input/IInputOwnershipPort.h"

#include "deskflow/input/ServerInputPolicyFactory.h"

namespace deskflow::input {

InputOwnershipServicePort::InputOwnershipServicePort(InputOwnershipService service) : m_service(std::move(service))
{
}

bool InputOwnershipServicePort::shouldRelayPointerToActive(
    const bool meshOutboundSessionConnected, const bool activeIsPrimary, const InputOrigin origin
) const
{
  return m_service.shouldRelayPointerToActive(meshOutboundSessionConnected, activeIsPrimary, origin);
}

bool InputOwnershipServicePort::shouldRelayKeyToActive(
    const bool meshOutboundSessionConnected, const bool activeIsPrimary, const InputOrigin origin
) const
{
  return m_service.shouldRelayKeyToActive(meshOutboundSessionConnected, activeIsPrimary, origin);
}

InputOwnershipServicePort::PrimaryMotionAction InputOwnershipServicePort::primaryMotion(
    const bool meshOutboundSessionConnected, const bool activeIsPrimary, const InputOrigin origin
) const
{
  return m_service.primaryMotion(meshOutboundSessionConnected, activeIsPrimary, origin);
}

bool InputOwnershipServicePort::shouldReclaimPrimaryFromPointer(
    const bool meshOutboundSessionConnected, const InputOrigin origin, const int32_t motionDx, const int32_t motionDy,
    const bool isButton, const MeshMillis msSinceLastSwitch
) const
{
  return m_service.shouldReclaimPrimaryFromPointer(
      meshOutboundSessionConnected, origin, motionDx, motionDy, isButton, msSinceLastSwitch
  );
}

bool InputOwnershipServicePort::shouldSuppressBorderSwitch(
    const bool meshOutboundSessionConnected, const MeshMillis msSinceLastSwitch
) const
{
  return m_service.shouldSuppressBorderSwitch(meshOutboundSessionConnected, msSinceLastSwitch);
}

void IInputOwnershipPort::nudgeCursorOffJumpZone(
    const int32_t ax, const int32_t ay, const int32_t aw, const int32_t ah, const int32_t zoneSize, int32_t &x,
    int32_t &y
)
{
  InputOwnershipService::nudgeCursorOffJumpZone(ax, ay, aw, ah, zoneSize, x, y);
}

InputOwnershipServicePort makeInputOwnershipPort(const ServerBootstrapOptions &bootstrap)
{
  return InputOwnershipServicePort{makeInputOwnershipService(bootstrap)};
}

} // namespace deskflow::input