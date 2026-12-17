/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/mesh/MeshRuntime.h"

#include "deskflow/mesh/LocalInputRouter.h"

#include <mutex>

namespace deskflow::mesh {

namespace {
std::mutex g_routerMutex;
LocalInputRouter g_router(QStringLiteral(""));
} // namespace

IInputRouter &runtimeInputRouter()
{
  return g_router;
}

void rebindRuntimeInputRouter(const QString &localScreenName)
{
  std::lock_guard lock(g_routerMutex);
  g_router = LocalInputRouter(localScreenName);
}

void notifyActiveScreenFromCore(const QString &screenName)
{
  std::lock_guard lock(g_routerMutex);
  g_router.onActiveScreenChanged(screenName);
}

} // namespace deskflow::mesh