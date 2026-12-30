/*
 * Deskflow-Pro
 */

#include "ports/INetworkMonitorPort.h"

#include "gui/core/NetworkMonitor.h"

namespace deskflow::gui::ports {

NetworkMonitorPort::NetworkMonitorPort(deskflow::gui::NetworkMonitor &monitor) : m_monitor(monitor)
{
}

deskflow::gui::NetworkMonitor &NetworkMonitorPort::monitor()
{
  return m_monitor;
}

void NetworkMonitorPort::startMonitoring(const int intervalMs)
{
  m_monitor.startMonitoring(intervalMs);
}

void NetworkMonitorPort::stopMonitoring()
{
  m_monitor.stopMonitoring();
}

QStringList NetworkMonitorPort::validAddresses() const
{
  return deskflow::gui::NetworkMonitor::validAddresses();
}

} // namespace deskflow::gui::ports