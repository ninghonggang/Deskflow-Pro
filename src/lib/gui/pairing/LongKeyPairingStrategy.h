/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "pairing/IPairingStrategy.h"

namespace deskflow::gui::pairing {

class LongKeyPairingStrategy final : public IPairingStrategy
{
public:
  [[nodiscard]] QString strategyId() const override;
  [[nodiscard]] LocalPairingInfo localPairingInfo() override;
  [[nodiscard]] PairingJoinResult joinPeer(const PairingJoinRequest &request) override;

private:
  QString ensureLocalGroupKey();
  static QString generateGroupKey();
};

void registerLongKeyPairingStrategy();

} // namespace deskflow::gui::pairing