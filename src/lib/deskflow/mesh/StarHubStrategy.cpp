/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/mesh/StarHubStrategy.h"

namespace deskflow::mesh {

StarHubStrategy::StarHubStrategy(QString hubScreenName) : m_hubScreenName(std::move(hubScreenName))
{
}

QString StarHubStrategy::strategyId() const
{
  return QStringLiteral("star-hub");
}

MeshRuntimePlan StarHubStrategy::buildPlan(const INodeRegistry &registry) const
{
  MeshRuntimePlan plan;
  const bool localIsHub =
      m_hubScreenName.compare(registry.localScreenName(), Qt::CaseInsensitive) == 0;
  plan.layoutAuthorityScreenName = m_hubScreenName;
  plan.listenOnDefaultPort = localIsHub;

  if (localIsHub) {
    return plan;
  }

  for (const auto &peer : registry.groupPeers()) {
    if (peer.screenName.compare(m_hubScreenName, Qt::CaseInsensitive) != 0) {
      continue;
    }
    MeshOutboundLink link;
    link.peer = peer;
    link.inputWhenLocalPrimary = false;
    plan.outboundLinks.append(link);
    break;
  }

  return plan;
}

} // namespace deskflow::mesh