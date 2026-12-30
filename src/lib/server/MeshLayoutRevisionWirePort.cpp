/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/mesh/IMeshLayoutRevisionWirePort.h"

#include "server/BaseClientProxy.h"
#include "server/MeshLayoutRevisionPublisher.h"

namespace deskflow::mesh {

namespace {

class ServerMeshLayoutRevisionWirePort final : public IMeshLayoutRevisionWirePort
{
public:
  void publishRevisionToPeer(BaseClientProxy *client, const QString &peerScreenName) override
  {
    publishLayoutRevisionToPeer(client, peerScreenName);
  }
};

} // namespace

IMeshLayoutRevisionWirePort &meshLayoutRevisionWirePort()
{
  static ServerMeshLayoutRevisionWirePort port;
  return port;
}

} // namespace deskflow::mesh