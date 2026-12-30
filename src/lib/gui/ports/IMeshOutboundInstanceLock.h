/*
 * Deskflow-Pro — single mesh-outbound core instance lock (GUI port, MB-M7)
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include <QString>

namespace deskflow::gui::ports {

class IMeshOutboundInstanceLock
{
public:
  virtual ~IMeshOutboundInstanceLock() = default;

  [[nodiscard]] virtual QString lockPath(const QString &settingsFilePath) const = 0;
  [[nodiscard]] virtual bool isLockHeld(const QString &settingsFilePath) const = 0;
};

class MeshOutboundInstanceLockPort final : public IMeshOutboundInstanceLock
{
public:
  [[nodiscard]] QString lockPath(const QString &settingsFilePath) const override;
  [[nodiscard]] bool isLockHeld(const QString &settingsFilePath) const override;
};

[[nodiscard]] IMeshOutboundInstanceLock &meshOutboundInstanceLock();

} // namespace deskflow::gui::ports