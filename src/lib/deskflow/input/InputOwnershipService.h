/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/input/InputOrigin.h"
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
    MeshMillis borderSwitchGraceMs{1200};
    int32_t minPhysicalMotion{12};
  };

  static ReclaimPolicy defaultReclaimPolicy()
  {
    return ReclaimPolicy{};
  }

  explicit InputOwnershipService(ReclaimPolicy policy = defaultReclaimPolicy());

  [[nodiscard]] bool shouldRelayPointerToActive(
      bool meshOutboundSessionConnected, bool activeIsPrimary, InputOrigin origin
  ) const;

  [[nodiscard]] bool shouldRelayKeyToActive(
      bool meshOutboundSessionConnected, bool activeIsPrimary, InputOrigin origin
  ) const;

  [[nodiscard]] PrimaryMotionAction primaryMotion(
      bool meshOutboundSessionConnected, bool activeIsPrimary, InputOrigin origin
  ) const;

  [[nodiscard]] bool shouldReclaimPrimaryFromPointer(
      bool meshOutboundSessionConnected,
      InputOrigin origin,
      int32_t motionDx,
      int32_t motionDy,
      bool isButton,
      MeshMillis msSinceLastSwitch
  ) const;

  [[nodiscard]] bool shouldDropInjectedPointerEvent(
      bool meshOutboundSessionConnected, bool activeIsPrimary, InputOrigin origin
  ) const;

  [[nodiscard]] bool shouldDropInjectedKeyEvent(
      bool meshOutboundSessionConnected, bool activeIsPrimary, InputOrigin origin
  ) const;

  [[nodiscard]] bool shouldSuppressBorderSwitch(
      bool meshOutboundSessionConnected, MeshMillis msSinceLastSwitch
  ) const;

  static void nudgeCursorOffJumpZone(
      int32_t ax, int32_t ay, int32_t aw, int32_t ah, int32_t zoneSize, int32_t &x, int32_t &y
  );

private:
  ReclaimPolicy m_reclaim;
};

} // namespace deskflow::input