/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/mesh/IInputRouter.h"

namespace deskflow::mesh {

class LocalInputRouter final : public IInputRouter
{
public:
  explicit LocalInputRouter(QString localScreenName);

  [[nodiscard]] QString activePrimaryScreen() const override;
  void onActiveScreenChanged(const QString &screenName) override;

private:
  QString m_localScreenName;
  QString m_activeScreen;
};

} // namespace deskflow::mesh