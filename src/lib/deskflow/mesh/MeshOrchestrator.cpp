/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/mesh/MeshOrchestrator.h"

namespace deskflow::mesh {

MeshOrchestrator::MeshOrchestrator(
    const IMeshConnectionStrategy &strategy, const INodeRegistry &registry, IInputRouter &inputRouter
)
    : m_strategy(strategy),
      m_registry(registry),
      m_inputRouter(inputRouter)
{
}

MeshRuntimePlan MeshOrchestrator::runtimePlan() const
{
  return m_strategy.buildPlan(m_registry);
}

QString MeshOrchestrator::layoutAuthorityScreenName() const
{
  return runtimePlan().layoutAuthorityScreenName;
}

void MeshOrchestrator::notifyActiveScreen(const QString &screenName)
{
  m_inputRouter.onActiveScreenChanged(screenName);
}

} // namespace deskflow::mesh