/*
 * Deskflow-Pro — default pairing peer-endpoint service wiring
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

namespace deskflow::pairing {
class PeerEndpointService;
}

namespace deskflow::common::adapters {

[[nodiscard]] deskflow::pairing::PeerEndpointService &peerEndpointService();

} // namespace deskflow::common::adapters