/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include <QString>

namespace deskflow::gui::pairing {

struct LocalPairingInfo
{
  QString screenName;
  QString groupKeyDisplay;
  bool keyGenerated = false;
};

struct PairingJoinRequest
{
  QString peerScreenName;
  QString peerAddress;
  QString pastedKey;
};

struct PairingJoinResult
{
  bool ok = false;
  QString errorMessage;
  QString remoteHost;
};

class IPairingStrategy
{
public:
  virtual ~IPairingStrategy() = default;

  [[nodiscard]] virtual QString strategyId() const = 0;

  [[nodiscard]] virtual LocalPairingInfo localPairingInfo() = 0;

  //! Validates pasted material and updates client settings when successful (no key in logs).
  [[nodiscard]] virtual PairingJoinResult joinPeer(const PairingJoinRequest &request) = 0;
};

} // namespace deskflow::gui::pairing