/*
 * Deskflow-Pro — isolated mesh-outbound deskflow-core client ini (GUI port)
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include <QString>

namespace deskflow::gui::ports {

class IMeshOutboundSettingsWriter
{
public:
  virtual ~IMeshOutboundSettingsWriter() = default;

  [[nodiscard]] virtual QString settingsFilePath() const = 0;
  /** Writes fresh ini for outbound core dialing \a peerHost; returns absolute ini path. */
  [[nodiscard]] virtual QString writeClientSettings(const QString &peerHost) const = 0;
  /** Copy trusted DBs/certificate into outbound session tls dir (e.g. after auto-trust). */
  virtual void syncTlsMaterialToOutboundSession() const = 0;
};

class MeshOutboundSettingsWriterPort final : public IMeshOutboundSettingsWriter
{
public:
  [[nodiscard]] QString settingsFilePath() const override;
  [[nodiscard]] QString writeClientSettings(const QString &peerHost) const override;
  void syncTlsMaterialToOutboundSession() const override;
};

[[nodiscard]] IMeshOutboundSettingsWriter &meshOutboundSettingsWriter();

} // namespace deskflow::gui::ports