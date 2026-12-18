/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/clipboard/CapabilityFlags.h"
#include "deskflow/clipboard/CapabilityRegistry.h"

#include <string>
#include <vector>

namespace deskflow::clipboard {

//! Application-layer clipboard file coordination (server-side policy).
class ClipboardOrchestrator
{
public:
  explicit ClipboardOrchestrator(CapabilityRegistry &registry);

  CapabilityRegistry &registry()
  {
    return m_registry;
  }

  const CapabilityRegistry &registry() const
  {
    return m_registry;
  }

  void registerPeerCapabilities(const std::string &peerName, bool legacyFileClipboardSupported);

  void unregisterPeer(const std::string &peerName);

  bool peerSupportsLazyFile(const std::string &peerName) const;

  bool peerSupportsLazyFile(bool legacyFileClipboardSupported, const std::string &peerName) const;

  //! Recomputes lazy file flag from registry + connected peer names (primary / server).
  void syncLazyFileClipboard(const std::vector<std::string> &secondaryPeerNames);

  //! Client-side lazy flag when connected to a 1.9+ server (no peer registry).
  static void syncClientLazyFileClipboard(bool serverSupportsLazyFile, CapabilitySet localFileCapabilities);

  //! Process-wide lazy file read (only writer: sync* methods in this class).
  static bool lazyFileClipboardEnabled();

private:
  CapabilityRegistry &m_registry;
};

} // namespace deskflow::clipboard