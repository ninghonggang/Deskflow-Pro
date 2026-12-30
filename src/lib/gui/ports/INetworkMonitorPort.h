/*
 * Deskflow-Pro — G-3 network address monitoring (GUI)
 */

#pragma once

#include <QStringList>

namespace deskflow::gui {
class NetworkMonitor;
}

namespace deskflow::gui::ports {

class INetworkMonitorPort
{
public:
  virtual ~INetworkMonitorPort() = default;

  [[nodiscard]] virtual deskflow::gui::NetworkMonitor &monitor() = 0;
  virtual void startMonitoring(int intervalMs = 3000) = 0;
  virtual void stopMonitoring() = 0;
  [[nodiscard]] virtual QStringList validAddresses() const = 0;
};

class NetworkMonitorPort final : public INetworkMonitorPort
{
public:
  explicit NetworkMonitorPort(deskflow::gui::NetworkMonitor &monitor);

  [[nodiscard]] deskflow::gui::NetworkMonitor &monitor() override;
  void startMonitoring(int intervalMs = 3000) override;
  void stopMonitoring() override;
  [[nodiscard]] QStringList validAddresses() const override;

private:
  deskflow::gui::NetworkMonitor &m_monitor;
};

} // namespace deskflow::gui::ports