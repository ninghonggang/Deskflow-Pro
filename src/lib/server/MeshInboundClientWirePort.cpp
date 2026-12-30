/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/mesh/IMeshInboundClientWirePort.h"

#include "base/Log.h"
#include "deskflow/ProtocolTypes.h"
#include "deskflow/ProtocolUtil.h"
#include "deskflow/mesh/HostStateBroadcast.h"
#include "deskflow/mesh/LayoutBroadcastService.h"
#include "server/BaseClientProxy.h"
#include "server/MeshLayoutRevisionPublisher.h"

#include <QString>

#include <cstring>

namespace deskflow::mesh {

namespace {

class ServerMeshInboundClientWirePort final : public IMeshInboundClientWirePort
{
public:
  MeshInboundWireResult tryHandle(
      const uint8_t messageCode[4], deskflow::IStream *stream, BaseClientProxy *client, const std::string &peerScreenName
  ) override
  {
    if (memcmp(messageCode, kMsgCLayoutPull, 4) == 0) {
      uint32_t requestedRevision = 0;
      if (ProtocolUtil::readf(stream, "%4i", &requestedRevision)) {
        handleLayoutPullRequest(client, QString::fromStdString(peerScreenName), requestedRevision);
      }
      return MeshInboundWireResult::Handled;
    }
    if (memcmp(messageCode, kMsgCLayoutOffer, 4) == 0) {
      QString json;
      if (LayoutBroadcastService::readLayoutOffer(stream, json)) {
        handleLayoutOfferFromClient(client, QString::fromStdString(peerScreenName), json);
      }
      return MeshInboundWireResult::Handled;
    }
    if (memcmp(messageCode, kMsgDHostState, 4) == 0) {
      HostStateWireFlags flags;
      if (HostStateBroadcast::readState(stream, flags)) {
        LOG_VERBOSE(
            "mesh HSTA from \"%s\" screensaver=%d locked=%d accepts=%d", peerScreenName.c_str(), flags.screensaver,
            flags.locked, flags.acceptsRemoteInput
        );
      }
      return MeshInboundWireResult::Handled;
    }
    return MeshInboundWireResult::NotHandled;
  }
};

} // namespace

IMeshInboundClientWirePort &meshInboundClientWirePort()
{
  static ServerMeshInboundClientWirePort port;
  return port;
}

} // namespace deskflow::mesh