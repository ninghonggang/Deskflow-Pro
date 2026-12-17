/*
 * Deskflow-Pro — frozen brand palette (docs/design/ui/MAIN_WINDOW_REDESIGN.md)
 */

#pragma once

#include "theme/IUiTheme.h"

namespace deskflow::gui::theme {

class ProBrandTheme final : public IUiTheme
{
public:
  [[nodiscard]] QString id() const override
  {
    return QStringLiteral("pro-brand");
  }
  void applyTo(QWidget *root) const override;

  [[nodiscard]] static QString stylesheet();
  [[nodiscard]] static QString screenLayoutStylesheet();
  void applyScreenLayout(QWidget *root) const;
};

} // namespace deskflow::gui::theme