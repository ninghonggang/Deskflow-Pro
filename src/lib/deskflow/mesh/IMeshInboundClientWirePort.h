/*
 * Deskflow-Pro — M-4+ DLRV/LPUL/LOFR/HSTA dispatch on inbound client streams
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include <cstdint>

#include <string>

namespace deskflow {
class IStream;
}

class BaseClientProxy;

namespace deskflow::mesh {

enum class MeshInboundWireResult {
  NotHandled,
  Handled,
};

class IMeshInboundClientWirePort
{
public:
  virtual ~IMeshInboundClientWirePort() = default;

  virtual MeshInboundWireResult tryHandle(
      const uint8_t messageCode[4], deskflow::IStream *stream, BaseClientProxy *client, const std::string &peerScreenName
  ) = 0;
};

[[nodiscard]] IMeshInboundClientWirePort &meshInboundClientWirePort();

} // namespace deskflow::mesh