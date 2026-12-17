/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "pairing/IPairingStrategy.h"

namespace deskflow::gui::pairing {

//! Manual address only (legacy client path); no group key UI semantics.
class StubPairingStrategy final : public IPairingStrategy
{
public:
  [[nodiscard]] QString strategyId() const override;
  [[nodiscard]] LocalPairingInfo localPairingInfo() override;
  [[nodiscard]] PairingJoinResult joinPeer(const PairingJoinRequest &request) override;
};

void registerStubPairingStrategy();

} // namespace deskflow::gui::pairing