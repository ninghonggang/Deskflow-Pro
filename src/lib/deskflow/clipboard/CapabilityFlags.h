/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include <cstdint>

namespace deskflow::clipboard {

using CapabilitySet = uint32_t;

inline constexpr CapabilitySet kProtoFileClipLazy = 1u << 0;
inline constexpr CapabilitySet kPlatformFileRead = 1u << 8;
inline constexpr CapabilitySet kPlatformFilePromise = 1u << 9;
inline constexpr CapabilitySet kPlatformPasteHook = 1u << 10;

inline constexpr CapabilitySet kLocalMacFileCapabilities =
    kPlatformFileRead | kPlatformFilePromise | kPlatformPasteHook;
inline constexpr CapabilitySet kLocalWinFileCapabilities = kPlatformFileRead | kPlatformFilePromise;

inline bool hasAll(CapabilitySet value, CapabilitySet required)
{
  return (value & required) == required;
}

} // namespace deskflow::clipboard