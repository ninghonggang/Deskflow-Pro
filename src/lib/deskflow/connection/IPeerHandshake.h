/*
 * Deskflow-Pro — Connection bounded context: post-TLS Barrier handshake
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/connection/PeerHandshakeTypes.h"

#include <string>

namespace deskflow {
class IStream;
}

namespace deskflow::connection {

/**
 * Consumes client→server bytes after HelloBack is parsed.
 * Wire details stay here; @ref ClientProxyUnknown only orchestrates I/O and timers.
 */
class IPeerHandshake
{
public:
  virtual ~IPeerHandshake() = default;

  /** @a minor protocol minor from HelloBack. */
  [[nodiscard]] virtual PeerHandshakeStep consumeServerSideExtensions(
      deskflow::IStream *stream, int16_t minor, const std::string &clientScreenName
  ) = 0;

  virtual void setAwaitingCatalogRetry(bool awaiting) = 0;
  [[nodiscard]] virtual const PeerHandshakeExtensions &lastResult() const = 0;
};

[[nodiscard]] IPeerHandshake &defaultPeerHandshake();

} // namespace deskflow::connection