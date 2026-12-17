/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "pairing/IPairingStrategy.h"

namespace deskflow::gui::ports {

class IPairingPort
{
public:
  virtual ~IPairingPort() = default;
  [[nodiscard]] virtual deskflow::gui::pairing::LocalPairingInfo localInfo() = 0;
  [[nodiscard]] virtual deskflow::gui::pairing::PairingJoinResult join(
      const deskflow::gui::pairing::PairingJoinRequest &request
  ) = 0;
};

class PairingStrategyPort final : public IPairingPort
{
public:
  [[nodiscard]] deskflow::gui::pairing::LocalPairingInfo localInfo() override;
  [[nodiscard]] deskflow::gui::pairing::PairingJoinResult join(
      const deskflow::gui::pairing::PairingJoinRequest &request
  ) override;
};

} // namespace deskflow::gui::ports