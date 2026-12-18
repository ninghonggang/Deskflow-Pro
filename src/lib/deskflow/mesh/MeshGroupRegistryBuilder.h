/*
 * Deskflow-Pro — build INodeRegistry from persisted pairing settings
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/mesh/StaticNodeRegistry.h"

namespace deskflow::mesh {

class MeshGroupRegistryBuilder
{
public:
  [[nodiscard]] static bool isLocalPeerHost(const QString &host);
  [[nodiscard]] static StaticNodeRegistry buildFromSettings();
};

} // namespace deskflow::mesh