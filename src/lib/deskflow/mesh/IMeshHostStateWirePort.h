/*
 * Deskflow-Pro — M-4+ HSTA broadcast to connected peers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include <vector>

namespace deskflow {
class IStream;
}

namespace deskflow::mesh {

class IMeshHostStateWirePort
{
public:
  virtual ~IMeshHostStateWirePort() = default;

  virtual void broadcastHostState(const std::vector<deskflow::IStream *> &streams) const = 0;
};

class BarrierMeshHostStateWirePort final : public IMeshHostStateWirePort
{
public:
  void broadcastHostState(const std::vector<deskflow::IStream *> &streams) const override;
};

[[nodiscard]] const IMeshHostStateWirePort &meshHostStateWirePort();

} // namespace deskflow::mesh