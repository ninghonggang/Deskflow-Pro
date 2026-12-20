/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "MeshOutboundIpc.h"

#include <utility>

namespace {

std::function<void(const QString &)> g_meshOutboundInputSwitchSink;

} // namespace

void ipcSetMeshOutboundInputSwitchSink(std::function<void(const QString &)> sink)
{
  g_meshOutboundInputSwitchSink = std::move(sink);
}

void ipcRequestMeshOutboundInputSwitchHint(const QString &targetScreen)
{
  if (g_meshOutboundInputSwitchSink) {
    g_meshOutboundInputSwitchSink(targetScreen);
  }
}