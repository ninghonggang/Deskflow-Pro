/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/input/InputOwnershipService.h"

namespace deskflow::input {

InputOwnershipService::InputOwnershipService(ReclaimPolicy policy) : m_reclaim(policy) {}

bool InputOwnershipService::shouldRelayPointerToActive(
    const bool meshOutboundSessionConnected, const bool activeIsPrimary, const bool localPhysical
) const
{
  if (!meshOutboundSessionConnected) {
    return true;
  }
  if (!localPhysical) {
    return false;
  }
  return true;
}

bool InputOwnershipService::shouldRelayKeyToActive(
    const bool meshOutboundSessionConnected, const bool activeIsPrimary, const bool localPhysical
) const
{
  return shouldRelayPointerToActive(meshOutboundSessionConnected, activeIsPrimary, localPhysical);
}

InputOwnershipService::PrimaryMotionAction InputOwnershipService::primaryMotion(
    const bool meshOutboundSessionConnected, const bool activeIsPrimary, const bool localPhysical
) const
{
  return deskflow::mesh::input::primaryMotionAction(meshOutboundSessionConnected, activeIsPrimary, localPhysical);
}

bool InputOwnershipService::shouldReclaimPrimaryFromPointer(
    const bool meshOutboundSessionConnected,
    const bool localPhysical,
    const int32_t motionDx,
    const int32_t motionDy,
    const bool isButton,
    const MeshMillis msSinceLastSwitch
) const
{
  return deskflow::mesh::input::shouldReclaimPrimaryFromMeshPointer(
      meshOutboundSessionConnected, localPhysical, motionDx, motionDy, isButton, msSinceLastSwitch,
      m_reclaim.graceAfterSwitchMs, m_reclaim.minPhysicalMotion
  );
}

bool InputOwnershipService::shouldDropInjectedPointerEvent(
    const bool meshOutboundSessionConnected, const bool activeIsPrimary, const bool localPhysical
) const
{
  if (!meshOutboundSessionConnected) {
    return false;
  }
  return !shouldRelayPointerToActive(meshOutboundSessionConnected, activeIsPrimary, localPhysical);
}

bool InputOwnershipService::shouldDropInjectedKeyEvent(
    const bool meshOutboundSessionConnected, const bool activeIsPrimary, const bool localPhysical
) const
{
  return shouldDropInjectedPointerEvent(meshOutboundSessionConnected, activeIsPrimary, localPhysical);
}

bool InputOwnershipService::shouldSuppressBorderSwitch(
    const bool meshOutboundSessionConnected, const MeshMillis msSinceLastSwitch
) const
{
  if (!meshOutboundSessionConnected || msSinceLastSwitch < 0) {
    return false;
  }
  return msSinceLastSwitch < m_reclaim.borderSwitchGraceMs;
}

} // namespace deskflow::input