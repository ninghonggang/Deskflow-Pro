/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/mesh/LocalInputRouter.h"

namespace deskflow::mesh {

LocalInputRouter::LocalInputRouter(QString localScreenName)
    : m_localScreenName(std::move(localScreenName)),
      m_activeScreen(m_localScreenName)
{
}

QString LocalInputRouter::activePrimaryScreen() const
{
  return m_activeScreen;
}

void LocalInputRouter::onActiveScreenChanged(const QString &screenName)
{
  if (!screenName.isEmpty()) {
    m_activeScreen = screenName;
  }
}

} // namespace deskflow::mesh