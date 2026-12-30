/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "ports/IPeerReachabilityPort.h"

#include "common/Settings.h"

namespace deskflow::gui::ports {

void PeerReachabilityPort::probeAsync(
    const deskflow::common::adapters::PeerReachabilityOptions &options, QObject *context,
    std::function<void(const deskflow::common::adapters::PeerReachabilityResult &)> onFinished
) const
{
  deskflow::common::adapters::PeerReachabilityProbe::probeAsync(options, context, std::move(onFinished));
}

deskflow::common::adapters::PeerReachabilityOptions PeerReachabilityPort::meshOutboundProbeOptions(
    const QString &host
) const
{
  deskflow::common::adapters::PeerReachabilityOptions opts;
  opts.host = host;
  const auto port = Settings::value(Settings::Core::Port).toUInt();
  opts.port = port > 0 ? static_cast<quint16>(port) : 24800;
  opts.tryPing = Settings::value(Settings::Pairing::MeshProbeUsePing).toBool();
  opts.usePlainTcpProbe = false;
  return opts;
}

IPeerReachabilityPort &peerReachabilityPort()
{
  static PeerReachabilityPort kPort;
  return kPort;
}

} // namespace deskflow::gui::ports