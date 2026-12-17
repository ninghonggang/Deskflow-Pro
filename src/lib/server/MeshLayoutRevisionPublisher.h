/*
 * Deskflow-Pro — push DLRV / handle LPUL on server (W-02)
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include <cstdint>

#include <QString>

class BaseClientProxy;

namespace deskflow::mesh {

void publishLayoutRevisionIfAuthority(BaseClientProxy *client, const QString &peerScreenName);
bool handleLayoutPullRequest(BaseClientProxy *client, const QString &peerScreenName, uint32_t requestedRevision);

} // namespace deskflow::mesh