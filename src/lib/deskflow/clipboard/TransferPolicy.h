/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/clipboard/ICapabilityRegistry.h"

#include <string>
#include <vector>

namespace deskflow::clipboard {

class TransferPolicy
{
public:
  //! Primary may read paths; every listed peer speaks protocol lazy file clip.
  static bool effectiveLazyFileClipboard(const ICapabilityRegistry &registry, const std::vector<std::string> &peerNames);

  static bool peerSupportsLazyFileProtocol(const ICapabilityRegistry &registry, const std::string &peerName);

  static CapabilitySet peerCapsFromLegacyFileClipboardSupported(bool fileClipboardSupported);

  static bool primarySupportsLazyOffers(const ICapabilityRegistry &registry);
};

} // namespace deskflow::clipboard