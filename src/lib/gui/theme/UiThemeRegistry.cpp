/*
 * Deskflow-Pro
 */

#include "theme/UiThemeRegistry.h"

#include "theme/ProBrandTheme.h"

namespace deskflow::gui::theme {

namespace {
std::unique_ptr<IUiTheme> g_theme;
}

const IUiTheme &UiThemeRegistry::active()
{
  if (!g_theme) {
    g_theme = std::make_unique<ProBrandTheme>();
  }
  return *g_theme;
}

void UiThemeRegistry::setTheme(std::unique_ptr<IUiTheme> theme)
{
  g_theme = std::move(theme);
}

} // namespace deskflow::gui::theme