/*
 * Deskflow-Pro — mesh joiner: primary server eager clipboard → outbound client → authority server
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/ClipboardTypes.h"

#include <cstdint>
#include <functional>
#include <string>

class QString;

[[nodiscard]] std::string decodeEagerClipboardMarshalledFromIpc(const QString &base64Marshalled);

void ipcSetMeshOutboundEagerClipboardSink(
    std::function<void(ClipboardID id, uint32_t seq, const std::string &marshalled)> handler
);

void ipcRequestMeshOutboundRelayEagerClipboard(ClipboardID id, uint32_t seq, const std::string &marshalled);

//! Primary server core: joiner node with mesh-outbound dial → push text/image to layout authority.
void meshRelayPrimaryEagerClipboardFromJoiner(ClipboardID id, uint32_t seq, const std::string &marshalled);
