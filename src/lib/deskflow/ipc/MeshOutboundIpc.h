/*
 * Deskflow-Pro — mesh-outbound core IPC (separate from primary core socket)
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include <QString>

#include <functional>

void ipcSetMeshOutboundInputSwitchSink(std::function<void(const QString &)> sink);
void ipcRequestMeshOutboundInputSwitchHint(const QString &targetScreen);