/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/connection/IPeerHandshake.h"

namespace deskflow::connection {

/** Barrier protocol 1.9+ server-side mesh extensions (DSCA catalog, etc.). */
class Barrier19PeerHandshake final : public IPeerHandshake
{
public:
  [[nodiscard]] PeerHandshakeStep consumeServerSideExtensions(
      deskflow::IStream *stream, int16_t minor, const std::string &clientScreenName
  ) override;

  void setAwaitingCatalogRetry(bool awaiting) override;
  [[nodiscard]] bool awaitingCatalogRetry() const;

  [[nodiscard]] const PeerHandshakeExtensions &lastResult() const override;

private:
  bool m_awaitingCatalogRetry = false;
  PeerHandshakeExtensions m_last;
};

[[nodiscard]] Barrier19PeerHandshake &defaultBarrier19PeerHandshake();

} // namespace deskflow::connection