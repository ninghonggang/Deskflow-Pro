/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Synergy App Ltd
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "common/Enums.h"
#include "deskflow/ClipboardTypes.h"

#include <QString>

#include <cstdint>
#include <functional>
#include <string>

//! D-01: symmetric mesh outbound peer session (read from Server event thread).
bool ipcMeshOutboundPeerConnectedForArbitration();
void ipcNotifyMeshOutboundPeerConnected(bool connected);

void ipcSendToClient(const QString &command, const QString &args = "");
void ipcSendConnectionState(deskflow::core::ConnectionState state);
void ipcSendClipboardProgress(const QString &direction, qint64 sent, qint64 total, const QString &peer);
void ipcSendMeshAuthorityLayout(quint64 revision, const QString &layoutJson);

using MeshRelayFileOfferHandler = std::function<void(ClipboardID id, uint32_t seq, const std::string &ownerScreen, const std::string &descriptor)>;
void ipcSetMeshRelayFileOfferHandler(MeshRelayFileOfferHandler handler);
void ipcDispatchMeshRelayFileOffer(ClipboardID id, uint32_t seq, const std::string &ownerScreen, const std::string &descriptor);
