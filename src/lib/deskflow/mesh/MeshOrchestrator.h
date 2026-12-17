/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/mesh/IMeshConnectionStrategy.h"
#include "deskflow/mesh/IInputRouter.h"
#include "deskflow/mesh/MeshTypes.h"

namespace deskflow::mesh {

class MeshOrchestrator
{
public:
  MeshOrchestrator(const IMeshConnectionStrategy &strategy, const INodeRegistry &registry, IInputRouter &inputRouter);

  [[nodiscard]] MeshRuntimePlan runtimePlan() const;
  [[nodiscard]] QString layoutAuthorityScreenName() const;
  void notifyActiveScreen(const QString &screenName);

private:
  const IMeshConnectionStrategy &m_strategy;
  const INodeRegistry &m_registry;
  IInputRouter &m_inputRouter;
  mutable MeshRuntimePlan m_cachedPlan;
  mutable bool m_planDirty = true;

  void refreshPlan() const;
};

} // namespace deskflow::mesh