/*
 * Deskflow-Pro
 */

#pragma once

class QDialog;
class ServerConfig;

namespace deskflow::gui::usecases {

class ScreenLayoutPresentation
{
public:
  static void apply(QDialog &dialog);
  static void applyMonitorHints(QDialog &dialog, const ServerConfig &config);
};

} // namespace deskflow::gui::usecases