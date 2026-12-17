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

void MeshOrchestrator::refreshPlan() const
{
  m_cachedPlan = m_strategy.buildPlan(m_registry);
  m_planDirty = false;
}

MeshRuntimePlan MeshOrchestrator::runtimePlan() const
{
  if (m_planDirty) {
    refreshPlan();
  }
  return m_cachedPlan;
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