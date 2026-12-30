/*
 * Deskflow-Pro — when UDP 24801 mesh peer discovery is allowed (MB-D6)
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

namespace deskflow::discovery {

class IDiscoveryPolicy
{
public:
  virtual ~IDiscoveryPolicy() = default;
  [[nodiscard]] virtual bool meshPeerDiscoveryEnabled() const = 0;
};

class TlsFingerprintDiscoveryPolicy final : public IDiscoveryPolicy
{
public:
  [[nodiscard]] bool meshPeerDiscoveryEnabled() const override;
};

[[nodiscard]] const IDiscoveryPolicy &defaultDiscoveryPolicy();

} // namespace deskflow::discovery