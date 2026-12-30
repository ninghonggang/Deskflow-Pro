/*
 * Deskflow-Pro
 */

#pragma once

#include "ports/ICoreProcessLauncherPort.h"

namespace deskflow::gui {
class CoreProcess;
}

namespace deskflow::gui::ports {

class CoreProcessLauncherPort final : public ICoreProcessLauncherPort
{
public:
  explicit CoreProcessLauncherPort(deskflow::gui::CoreProcess &process);

  bool isStarted() const override;
  void start() override;
  void stop() override;
  void restart() override;

private:
  deskflow::gui::CoreProcess &m_process;
};

} // namespace deskflow::gui::ports