/*
 * Deskflow-Pro — symmetric mesh outbound deskflow-core (GUI application port)
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include <QString>

namespace deskflow::gui {
class MeshOutboundProcess;
}

namespace deskflow::gui::ports {

class IMeshOutboundLauncher
{
public:
  virtual ~IMeshOutboundLauncher() = default;

  [[nodiscard]] virtual bool isRunning() const = 0;
  [[nodiscard]] virtual bool isPeerConnected() const = 0;
  virtual void start(const QString &settingsFilePath) = 0;
  virtual void stop() = 0;
  virtual void notePeerLinkEstablished() = 0;
};

class MeshOutboundProcessPort final : public IMeshOutboundLauncher
{
public:
  explicit MeshOutboundProcessPort(deskflow::gui::MeshOutboundProcess &process);

  [[nodiscard]] bool isRunning() const override;
  [[nodiscard]] bool isPeerConnected() const override;
  void start(const QString &settingsFilePath) override;
  void stop() override;
  void notePeerLinkEstablished() override;

private:
  deskflow::gui::MeshOutboundProcess &m_process;
};

} // namespace deskflow::gui::ports