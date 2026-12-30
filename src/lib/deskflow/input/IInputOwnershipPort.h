/*
 * Deskflow-Pro — input ownership policy port used by Server (MB-I1)
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/input/InputOrigin.h"
#include "deskflow/input/InputOwnershipService.h"
#include "deskflow/input/ServerBootstrapOptions.h"

namespace deskflow::input {

class IInputOwnershipPort
{
public:
  virtual ~IInputOwnershipPort() = default;

  using MeshMillis = InputOwnershipService::MeshMillis;
  using PrimaryMotionAction = InputOwnershipService::PrimaryMotionAction;

  [[nodiscard]] virtual bool shouldRelayPointerToActive(
      bool meshOutboundSessionConnected, bool activeIsPrimary, InputOrigin origin
  ) const = 0;

  [[nodiscard]] virtual bool shouldRelayKeyToActive(
      bool meshOutboundSessionConnected, bool activeIsPrimary, InputOrigin origin
  ) const = 0;

  [[nodiscard]] virtual PrimaryMotionAction primaryMotion(
      bool meshOutboundSessionConnected, bool activeIsPrimary, InputOrigin origin
  ) const = 0;

  [[nodiscard]] virtual bool shouldReclaimPrimaryFromPointer(
      bool meshOutboundSessionConnected, InputOrigin origin, int32_t motionDx, int32_t motionDy, bool isButton,
      MeshMillis msSinceLastSwitch
  ) const = 0;

  [[nodiscard]] virtual bool shouldSuppressBorderSwitch(
      bool meshOutboundSessionConnected, MeshMillis msSinceLastSwitch
  ) const = 0;

  static void nudgeCursorOffJumpZone(
      int32_t ax, int32_t ay, int32_t aw, int32_t ah, int32_t zoneSize, int32_t &x, int32_t &y
  );
};

class InputOwnershipServicePort final : public IInputOwnershipPort
{
public:
  explicit InputOwnershipServicePort(InputOwnershipService service);

  [[nodiscard]] bool shouldRelayPointerToActive(
      bool meshOutboundSessionConnected, bool activeIsPrimary, InputOrigin origin
  ) const override;

  [[nodiscard]] bool shouldRelayKeyToActive(
      bool meshOutboundSessionConnected, bool activeIsPrimary, InputOrigin origin
  ) const override;

  [[nodiscard]] PrimaryMotionAction primaryMotion(
      bool meshOutboundSessionConnected, bool activeIsPrimary, InputOrigin origin
  ) const override;

  [[nodiscard]] bool shouldReclaimPrimaryFromPointer(
      bool meshOutboundSessionConnected, InputOrigin origin, int32_t motionDx, int32_t motionDy, bool isButton,
      MeshMillis msSinceLastSwitch
  ) const override;

  [[nodiscard]] bool shouldSuppressBorderSwitch(
      bool meshOutboundSessionConnected, MeshMillis msSinceLastSwitch
  ) const override;

private:
  InputOwnershipService m_service;
};

[[nodiscard]] InputOwnershipServicePort makeInputOwnershipPort(const ServerBootstrapOptions &bootstrap);

} // namespace deskflow::input