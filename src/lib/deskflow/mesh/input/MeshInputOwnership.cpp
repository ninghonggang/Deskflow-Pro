/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/mesh/input/MeshInputOwnership.h"

#include <cstdlib>

namespace deskflow::mesh::input {

PrimaryMotionAction primaryMotionAction(
    const bool meshOutboundPeerConnected, const bool activeIsPrimary, const bool localPhysical
)
{
  if (!meshOutboundPeerConnected) {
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

bool shouldReclaimPrimaryFromMeshPointer(
    const bool meshOutboundPeerConnected,
    const bool localPhysical,
    const int32_t motionDx,
    const int32_t motionDy,
    const bool isButton,
    const MeshMillis msSinceLastSwitch,
    const MeshMillis reclaimGraceMs,
    const int32_t reclaimMinMotion
)
{
  if (!localPhysical) {
    if (!meshOutboundPeerConnected) {
      return false;
    }
    return isButton || (std::abs(motionDx) + std::abs(motionDy) >= 1);
  }

  if (meshOutboundPeerConnected) {
    return false;
  }

  if (msSinceLastSwitch >= 0 && msSinceLastSwitch < reclaimGraceMs) {
    return false;
  }
  if (isButton) {
    return true;
  }
  return std::abs(motionDx) + std::abs(motionDy) >= reclaimMinMotion;
}

bool shouldRelayMouseButtonToActive(
    const bool meshOutboundPeerConnected, const bool activeIsPrimary, const bool localPhysical
)
{
  if (!meshOutboundPeerConnected) {
    return true;
  }
  if (activeIsPrimary && !localPhysical) {
    return false;
  }
  if (!activeIsPrimary && !localPhysical) {
    return false;
  }
  return true;
}

bool shouldRelayKeyToActive(
    const bool meshOutboundPeerConnected, const bool activeIsPrimary, const bool localPhysical
)
{
  return shouldRelayMouseButtonToActive(meshOutboundPeerConnected, activeIsPrimary, localPhysical);
}

} // namespace deskflow::mesh::input