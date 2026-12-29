/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include <cstdint>

//! Win hook thread relay: pack int32 payload + injected flag into PostThreadMessage lParam.
namespace deskflow::win_hook_relay {

#if defined(_WIN64) || !defined(_WIN32)

inline constexpr std::uint64_t kRelayFromInjectedLParamBit = UINT64_C(1) << 32;
inline constexpr std::uint64_t kRelayExecutionLParamBit = UINT64_C(1) << 33;

inline std::uint64_t packInt32LParamRelay(std::int32_t payload, bool fromInjected, bool relayExecution)
{
  std::uint64_t packed = static_cast<std::uint32_t>(payload);
  if (fromInjected) {
    packed |= kRelayFromInjectedLParamBit;
  }
  if (relayExecution) {
    packed |= kRelayExecutionLParamBit;
  }
  return packed;
}

inline void unpackInt32LParamRelay(
    std::uint64_t packed, std::int32_t &payload, bool &fromInjected, bool &relayExecution
)
{
  fromInjected = (packed & kRelayFromInjectedLParamBit) != 0;
  relayExecution = (packed & kRelayExecutionLParamBit) != 0;
  payload = static_cast<std::int32_t>(static_cast<std::uint32_t>(packed & UINT64_C(0xffffffff)));
}

#else

std::uint64_t packInt32LParamRelay(std::int32_t payload, bool fromInjected, bool relayExecution);
void unpackInt32LParamRelay(
    std::uint64_t packed, std::int32_t &payload, bool &fromInjected, bool &relayExecution
);

#endif

} // namespace deskflow::win_hook_relay