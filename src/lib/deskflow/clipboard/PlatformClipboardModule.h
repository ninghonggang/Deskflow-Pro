/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/clipboard/CapabilityFlags.h"

#include <memory>

class IPlatformComputer;

namespace deskflow::clipboard {

class IClipboardFilePort;

//! Static platform module (Phase 1 — link-time registration).
class PlatformClipboardModule
{
public:
  static CapabilitySet localFileCapabilities();

  static std::unique_ptr<IClipboardFilePort> createFilePort(IPlatformComputer *computer);
};

} // namespace deskflow::clipboard