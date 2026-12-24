/*
 * Deskflow-Pro — ROAM discovery / dial policy (testable, no I/O)
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

namespace deskflow::gui::usecases {

/** When false, defer mesh-outbound launch and run peer discovery first (stale DHCP). */
bool shouldLaunchOutboundToPeer(bool tcpPortReachable);

/** Broadcast LAN query before directed hint unicast (ROAM-2). */
bool preferBroadcastBeforeDirectedHints();

} // namespace deskflow::gui::usecases