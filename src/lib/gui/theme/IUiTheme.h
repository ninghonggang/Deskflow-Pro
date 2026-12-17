/*
 * Deskflow-Pro — GUI theme port (replaceable implementation)
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include <QString>

class QWidget;

namespace deskflow::gui::theme {

class IUiTheme
{
public:
  virtual ~IUiTheme() = default;

  [[nodiscard]] virtual QString id() const = 0;
  virtual void applyTo(QWidget *root) const = 0;
};

} // namespace deskflow::gui::theme