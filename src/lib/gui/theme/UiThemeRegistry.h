/*
 * Deskflow-Pro — static theme module registry
 */

#pragma once

#include "theme/IUiTheme.h"

#include <memory>

namespace deskflow::gui::theme {

class UiThemeRegistry
{
public:
  static const IUiTheme &active();
  static void setTheme(std::unique_ptr<IUiTheme> theme);

private:
  UiThemeRegistry() = default;
};

} // namespace deskflow::gui::theme