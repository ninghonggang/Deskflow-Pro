/*
 * Deskflow-Pro — M-4+ DLRV push on server peer connect
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include <QString>

class BaseClientProxy;

namespace deskflow::mesh {

class IMeshLayoutRevisionWirePort
{
public:
  virtual ~IMeshLayoutRevisionWirePort() = default;

  virtual void publishRevisionToPeer(BaseClientProxy *client, const QString &peerScreenName) = 0;
};

[[nodiscard]] IMeshLayoutRevisionWirePort &meshLayoutRevisionWirePort();

} // namespace deskflow::mesh