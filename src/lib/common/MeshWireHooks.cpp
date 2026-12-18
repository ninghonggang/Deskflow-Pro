/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "common/MeshWireHooks.h"

namespace deskflow::mesh::wire {

namespace {
SendScreenCatalogFn g_sendScreenCatalog = nullptr;
SendInputSwitchHintFn g_sendInputSwitchHint = nullptr;
}

void setSendScreenCatalog(SendScreenCatalogFn handler)
{
  g_sendScreenCatalog = handler;
}

void sendScreenCatalogIfConfigured(deskflow::IStream *stream)
{
  if (g_sendScreenCatalog && stream) {
    g_sendScreenCatalog(stream);
  }
}

void setSendInputSwitchHint(SendInputSwitchHintFn handler)
{
  g_sendInputSwitchHint = handler;
}

void sendInputSwitchHintIfConfigured(deskflow::IStream *stream, const QString &targetScreenName)
{
  if (g_sendInputSwitchHint && stream) {
    g_sendInputSwitchHint(stream, targetScreenName);
  }
}

} // namespace deskflow::mesh::wire