/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/clipboard/ICapabilityRegistry.h"

#include <map>
#include <string>

namespace deskflow::clipboard {

class CapabilityRegistry final : public ICapabilityRegistry
{
public:
  void setLocalPrimaryCapabilities(CapabilitySet caps) override;
  CapabilitySet localPrimaryCapabilities() const override;

  void setPeerCapabilities(const std::string &peerName, CapabilitySet caps) override;
  void removePeer(const std::string &peerName) override;
  CapabilitySet peerCapabilities(const std::string &peerName) const override;
  bool peerSupports(const std::string &peerName, CapabilitySet required) const override;

private:
  CapabilitySet m_localPrimary = 0;
  std::map<std::string, CapabilitySet> m_peers;
};

} // namespace deskflow::clipboard