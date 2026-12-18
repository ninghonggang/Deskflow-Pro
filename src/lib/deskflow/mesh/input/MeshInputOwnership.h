/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include <cstdint>

using MeshMillis = std::int64_t;

namespace deskflow::mesh::input {

//! Pure rules for D-01b input ownership (symmetric mesh dual-core).
enum class PrimaryMotionAction {
  LocalBorderSwitch,
  UpdateInjectedPositionOnly,
  ReclaimPrimaryFromInjected,
  ReclaimPrimaryFromPhysical,
  ForwardToRemote,
};

[[nodiscard]] PrimaryMotionAction primaryMotionAction(
    bool meshOutboundPeerConnected, bool activeIsPrimary, bool localPhysical
);

[[nodiscard]] bool shouldReclaimPrimaryFromMeshPointer(
    bool meshOutboundPeerConnected,
    bool localPhysical,
    int32_t motionDx,
    int32_t motionDy,
    bool isButton,
    MeshMillis msSinceLastSwitch,
    MeshMillis reclaimGraceMs,
    int32_t reclaimMinMotion
);

[[nodiscard]] bool shouldRelayMouseButtonToActive(
    bool meshOutboundPeerConnected, bool activeIsPrimary, bool localPhysical
);

[[nodiscard]] bool shouldRelayKeyToActive(
    bool meshOutboundPeerConnected, bool activeIsPrimary, bool localPhysical
);

} // namespace deskflow::mesh::input