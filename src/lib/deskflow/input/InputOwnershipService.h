/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/mesh/input/MeshInputOwnership.h"

#include <cstdint>

namespace deskflow::input {

//! Pure mesh input ownership / relay policy (no Qt, no Settings).
class InputOwnershipService
{
public:
  using MeshMillis = ::MeshMillis;
  using PrimaryMotionAction = deskflow::mesh::input::PrimaryMotionAction;

  struct ReclaimPolicy {
    MeshMillis graceAfterSwitchMs{600};
    MeshMillis borderSwitchGraceMs{400};
    int32_t minPhysicalMotion{12};
  };

  static ReclaimPolicy defaultReclaimPolicy()
  {
    return ReclaimPolicy{};
  }

  explicit InputOwnershipService(ReclaimPolicy policy = defaultReclaimPolicy());

  [[nodiscard]] bool shouldRelayPointerToActive(
      bool meshOutboundSessionConnected, bool activeIsPrimary, bool localPhysical
  ) const;

  [[nodiscard]] bool shouldRelayKeyToActive(
      bool meshOutboundSessionConnected, bool activeIsPrimary, bool localPhysical
  ) const;

  [[nodiscard]] PrimaryMotionAction primaryMotion(
      bool meshOutboundSessionConnected, bool activeIsPrimary, bool localPhysical
  ) const;

  [[nodiscard]] bool shouldReclaimPrimaryFromPointer(
      bool meshOutboundSessionConnected,
      bool localPhysical,
      int32_t motionDx,
      int32_t motionDy,
      bool isButton,
      MeshMillis msSinceLastSwitch
  ) const;

  [[nodiscard]] bool shouldDropInjectedPointerEvent(
      bool meshOutboundSessionConnected, bool activeIsPrimary, bool localPhysical
  ) const;

  [[nodiscard]] bool shouldDropInjectedKeyEvent(
      bool meshOutboundSessionConnected, bool activeIsPrimary, bool localPhysical
  ) const;

  [[nodiscard]] bool shouldSuppressBorderSwitch(
      bool meshOutboundSessionConnected, MeshMillis msSinceLastSwitch
  ) const;

private:
  ReclaimPolicy m_reclaim;
};

} // namespace deskflow::input