/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/input/InputOwnershipService.h"

#include <algorithm>
#include <cstdlib>

namespace deskflow::input {

InputOwnershipService::InputOwnershipService(ReclaimPolicy policy) : m_reclaim(policy) {}

bool InputOwnershipService::shouldRelayPointerToActive(
    const bool meshOutboundSessionConnected, const bool activeIsPrimary, const InputOrigin origin
) const
{
  (void)activeIsPrimary;
  if (!meshOutboundSessionConnected) {
    return true;
  }
  return origin != InputOrigin::OutboundEcho;
}

bool InputOwnershipService::shouldRelayKeyToActive(
    const bool meshOutboundSessionConnected, const bool activeIsPrimary, const InputOrigin origin
) const
{
  return shouldRelayPointerToActive(meshOutboundSessionConnected, activeIsPrimary, origin);
}

InputOwnershipService::PrimaryMotionAction InputOwnershipService::primaryMotion(
    const bool meshOutboundSessionConnected, const bool activeIsPrimary, const InputOrigin origin
) const
{
  if (!meshOutboundSessionConnected) {
    if (activeIsPrimary) {
      return PrimaryMotionAction::LocalBorderSwitch;
    }
    return origin == InputOrigin::LocalPhysical ? PrimaryMotionAction::ReclaimPrimaryFromPhysical
                                                : PrimaryMotionAction::ForwardToRemote;
  }
  if (origin == InputOrigin::RelayExecution) {
    return activeIsPrimary ? PrimaryMotionAction::UpdateInjectedPositionOnly
                           : PrimaryMotionAction::ForwardToRemote;
  }
  if (origin == InputOrigin::OutboundEcho) {
    return activeIsPrimary ? PrimaryMotionAction::UpdateInjectedPositionOnly
                           : PrimaryMotionAction::ReclaimPrimaryFromInjected;
  }
  if (!activeIsPrimary) {
    return PrimaryMotionAction::ForwardToRemote;
  }
  return PrimaryMotionAction::LocalBorderSwitch;
}

bool InputOwnershipService::shouldReclaimPrimaryFromPointer(
    const bool meshOutboundSessionConnected,
    const InputOrigin origin,
    const int32_t motionDx,
    const int32_t motionDy,
    const bool isButton,
    const MeshMillis msSinceLastSwitch
) const
{
  if (origin != InputOrigin::LocalPhysical) {
    return false;
  }
  if (meshOutboundSessionConnected) {
    return false;
  }
  if (msSinceLastSwitch >= 0 && msSinceLastSwitch < m_reclaim.graceAfterSwitchMs) {
    return false;
  }
  if (isButton) {
    return true;
  }
  return std::abs(motionDx) + std::abs(motionDy) >= m_reclaim.minPhysicalMotion;
}

void InputOwnershipService::nudgeCursorOffJumpZone(
    const int32_t ax, const int32_t ay, const int32_t aw, const int32_t ah, const int32_t zoneSize, int32_t &x,
    int32_t &y
)
{
  const int32_t inset = zoneSize + 3;
  if (x < ax + zoneSize) {
    x = std::min(ax + aw - 1, ax + inset);
  } else if (x >= ax + aw - zoneSize) {
    x = std::max(ax, ax + aw - 1 - inset);
  }
  if (y < ay + zoneSize) {
    y = std::min(ay + ah - 1, ay + inset);
  } else if (y >= ay + ah - zoneSize) {
    y = std::max(ay, ay + ah - 1 - inset);
  }
}

bool InputOwnershipService::shouldDropInjectedPointerEvent(
    const bool meshOutboundSessionConnected, const bool activeIsPrimary, const InputOrigin origin
) const
{
  if (!meshOutboundSessionConnected) {
    return false;
  }
  return origin == InputOrigin::OutboundEcho;
}

bool InputOwnershipService::shouldDropInjectedKeyEvent(
    const bool meshOutboundSessionConnected, const bool activeIsPrimary, const InputOrigin origin
) const
{
  return shouldDropInjectedPointerEvent(meshOutboundSessionConnected, activeIsPrimary, origin);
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