/*
 * Deskflow-Pro — consume/send mesh W-01 catalog during handshake
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include <QString>

namespace deskflow {
class IStream;
}

namespace deskflow::mesh {

struct MeshCatalogConsumeResult
{
  bool consumed = false;
  QString hostStableId;
  bool accepted = false;
};

/** After HelloBack: read optional `DSCA`, reply `SCAK`, return host stable id. */
MeshCatalogConsumeResult tryConsumeClientScreenCatalog(deskflow::IStream *stream, int16_t clientMinor);

void registerMeshClientWireHooks();

} // namespace deskflow::mesh