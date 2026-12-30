/*
 * Deskflow-Pro — mesh outbound peer reachability probe (GUI port)
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "common/adapters/PeerReachabilityProbe.h"

#include <functional>

class QObject;

namespace deskflow::gui::ports {

class IPeerReachabilityPort
{
public:
  virtual ~IPeerReachabilityPort() = default;

  virtual void probeAsync(
      const deskflow::common::adapters::PeerReachabilityOptions &options, QObject *context,
      std::function<void(const deskflow::common::adapters::PeerReachabilityResult &)> onFinished
  ) const = 0;

  [[nodiscard]] virtual deskflow::common::adapters::PeerReachabilityOptions meshOutboundProbeOptions(
      const QString &host
  ) const = 0;
};

class PeerReachabilityPort final : public IPeerReachabilityPort
{
public:
  void probeAsync(
      const deskflow::common::adapters::PeerReachabilityOptions &options, QObject *context,
      std::function<void(const deskflow::common::adapters::PeerReachabilityResult &)> onFinished
  ) const override;

  [[nodiscard]] deskflow::common::adapters::PeerReachabilityOptions meshOutboundProbeOptions(
      const QString &host
  ) const override;
};

[[nodiscard]] IPeerReachabilityPort &peerReachabilityPort();

} // namespace deskflow::gui::ports