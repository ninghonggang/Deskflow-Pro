/*
 * Deskflow-Pro — G-2 primary deskflow-core process control
 */

#pragma once

namespace deskflow::gui::ports {

class ICoreProcessLauncherPort
{
public:
  virtual ~ICoreProcessLauncherPort() = default;

  virtual bool isStarted() const = 0;
  virtual void start() = 0;
  virtual void stop() = 0;
  virtual void restart() = 0;
};

} // namespace deskflow::gui::ports