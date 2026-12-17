/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "common/MeshWireHooks.h"

namespace deskflow::mesh::wire {

namespace {
SendScreenCatalogFn g_sendScreenCatalog = nullptr;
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

} // namespace deskflow::mesh::wire