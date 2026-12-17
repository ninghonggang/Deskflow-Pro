/*
 * Deskflow-Pro — mesh grouping types (Phase 3b)
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include <QtGlobal>

#include <QString>
#include <QVector>

namespace deskflow::mesh {

constexpr quint16 kDefaultDeskflowPort = 24800;

struct MeshPeerEndpoint
{
  QString screenName;
  QString host;
  quint16 port = kDefaultDeskflowPort;
  /** Host-level stable id (catalog handshake); empty until known (M1). */
  QString stableId;
};

/** One outbound TCP link the local GUI/core should maintain toward a group peer. */
struct MeshOutboundLink
{
  MeshPeerEndpoint peer;
  /** When true, this link carries input when local node is active primary (ShareMouse-style). */
  bool inputWhenLocalPrimary = true;
};

/** Runtime plan produced by MeshOrchestrator (no wire I/O here). */
struct MeshRuntimePlan
{
  bool listenOnDefaultPort = false;
  QString layoutAuthorityScreenName;
  QString layoutAuthorityStableId;
  QVector<MeshOutboundLink> outboundLinks;
};

} // namespace deskflow::mesh