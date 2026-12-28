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
  if (!meshOutboundSessionConnected) {
    if (activeIsPrimary) {
      return PrimaryMotionAction::LocalBorderSwitch;
    }
    return localPhysical ? PrimaryMotionAction::ReclaimPrimaryFromPhysical : PrimaryMotionAction::ForwardToRemote;
  }
  if (activeIsPrimary && !localPhysical) {
    return PrimaryMotionAction::UpdateInjectedPositionOnly;
  }
  if (!activeIsPrimary && !localPhysical) {
    return PrimaryMotionAction::ReclaimPrimaryFromInjected;
  }
  if (!activeIsPrimary && localPhysical) {
    return PrimaryMotionAction::ForwardToRemote;
  }
  return PrimaryMotionAction::LocalBorderSwitch;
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
  if (!localPhysical) {
    if (!meshOutboundSessionConnected) {
      return false;
    }
    if (msSinceLastSwitch >= 0 && msSinceLastSwitch < m_reclaim.graceAfterSwitchMs) {
      return false;
    }
    return isButton || (std::abs(motionDx) + std::abs(motionDy) >= 1);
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