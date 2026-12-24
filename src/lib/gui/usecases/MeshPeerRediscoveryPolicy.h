/*
 * Deskflow-Pro — ROAM discovery / dial policy (testable, no I/O)
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

namespace deskflow::gui::usecases {

/** When false, defer mesh-outbound launch and run peer discovery first (stale DHCP). */
bool shouldLaunchOutboundToPeer(bool tcpPortReachable);

/**
 * DHCP stale path: broadcast before directed hints.
 * Stable path: directed hints first, then broadcast.
 */
bool preferBroadcastBeforeDirectedHints(bool stalePeerReachability);

} // namespace deskflow::gui::usecases