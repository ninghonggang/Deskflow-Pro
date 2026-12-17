/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/clipboard/CapabilityFlags.h"

#include <string>

namespace deskflow::clipboard {

class ICapabilityRegistry
{
public:
  virtual ~ICapabilityRegistry() = default;

  virtual void setLocalPrimaryCapabilities(CapabilitySet caps) = 0;

  virtual CapabilitySet localPrimaryCapabilities() const = 0;

  virtual void setPeerCapabilities(const std::string &peerName, CapabilitySet caps) = 0;

  virtual void removePeer(const std::string &peerName) = 0;

  virtual CapabilitySet peerCapabilities(const std::string &peerName) const = 0;

  virtual bool peerSupports(const std::string &peerName, CapabilitySet required) const = 0;
};

} // namespace deskflow::clipboard