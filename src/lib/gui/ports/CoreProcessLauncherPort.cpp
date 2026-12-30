/*
 * Deskflow-Pro
 */

#include "ports/CoreProcessLauncherPort.h"

#include "core/CoreProcess.h"

namespace deskflow::gui::ports {

CoreProcessLauncherPort::CoreProcessLauncherPort(deskflow::gui::CoreProcess &process) : m_process(process)
{
}

bool CoreProcessLauncherPort::isStarted() const
{
  return m_process.isStarted();
}

void CoreProcessLauncherPort::start()
{
  m_process.start();
}

void CoreProcessLauncherPort::stop()
{
  m_process.stop();
}

void CoreProcessLauncherPort::restart()
{
  m_process.restart();
}

} // namespace deskflow::gui::ports