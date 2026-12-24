/*
 * Deskflow-Pro — mesh-outbound file clipboard relay (primary server ↔ outbound client core)
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/ClipboardTypes.h"

#include <QString>

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

//! Outbound client core: serve paste-time fetch over the mesh TLS link.
void ipcSetMeshOutboundFilePasteFetchHandler(
    std::function<std::vector<std::string>(ClipboardID id, uint32_t seq, int itemIndex)> handler
);

//! Primary server core: paste-time fetch via mesh-outbound IPC (blocking).
std::vector<std::string> ipcMeshOutboundFilePasteFetch(ClipboardID id, uint32_t seq, int itemIndex);

//! Outbound client → GUI → primary: relay COFR metadata only (D-01 clipboard disabled).
void ipcNotifyMeshRelayFileOffer(ClipboardID id, uint32_t seq, const std::string &ownerScreen, const std::string &descriptor);

//! Mesh-outbound IPC server dispatches paste fetch to the registered handler.
std::vector<std::string> ipcDispatchMeshOutboundPasteFetch(ClipboardID id, uint32_t seq, int itemIndex);

//! Decode descriptor embedded in meshRelayFileOffer GUI ipc args.
std::string decodeDescriptorFromIpc(const QString &base64Descriptor);