/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/mesh/SymmetricListenAndDialStrategy.h"

namespace deskflow::mesh {

QString SymmetricListenAndDialStrategy::strategyId() const
{
  return QStringLiteral("symmetric-listen-dial");
}

QString SymmetricListenAndDialStrategy::electLayoutAuthority(const INodeRegistry &registry)
{
  QString authority = registry.localScreenName();
  for (const auto &peer : registry.groupPeers()) {
    if (peer.screenName.isEmpty()) {
      continue;
    }
    if (authority.isEmpty() || QString::compare(peer.screenName, authority, Qt::CaseInsensitive) < 0) {
      authority = peer.screenName;
    }
  }
  return authority;
}

MeshRuntimePlan SymmetricListenAndDialStrategy::buildPlan(const INodeRegistry &registry) const
{
  MeshRuntimePlan plan;
  plan.listenOnDefaultPort = true;
  plan.layoutAuthorityScreenName = electLayoutAuthority(registry);

  for (const auto &peer : registry.groupPeers()) {
    if (peer.screenName.compare(registry.localScreenName(), Qt::CaseInsensitive) == 0) {
      continue;
    }
    MeshOutboundLink link;
    link.peer = peer;
    link.inputWhenLocalPrimary = true;
    plan.outboundLinks.append(link);
  }

  return plan;
}

} // namespace deskflow::mesh