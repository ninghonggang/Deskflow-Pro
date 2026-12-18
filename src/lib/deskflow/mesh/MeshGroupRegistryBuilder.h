/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/mesh/ILocalAddressProbe.h"
#include "deskflow/mesh/MeshGroupSnapshot.h"
#include "deskflow/mesh/StaticNodeRegistry.h"

class QString;

namespace deskflow::mesh {

class MeshGroupRegistryBuilder
{
public:
  [[nodiscard]] static StaticNodeRegistry buildFromSnapshot(const MeshGroupSnapshot &snapshot,
                                                            const ILocalAddressProbe &probe);
  [[nodiscard]] static bool isLocalPeerHost(const QString &host, const ILocalAddressProbe &probe);
};

} // namespace deskflow::mesh