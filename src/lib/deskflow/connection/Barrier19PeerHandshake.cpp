/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/connection/Barrier19PeerHandshake.h"

#include "base/Log.h"
#include "deskflow/mesh/MeshScreenCatalogHandshake.h"
#include "io/IStream.h"

namespace deskflow::connection {

Barrier19PeerHandshake &defaultBarrier19PeerHandshake()
{
  static Barrier19PeerHandshake instance;
  return instance;
}

IPeerHandshake &defaultPeerHandshake()
{
  return defaultBarrier19PeerHandshake();
}

void Barrier19PeerHandshake::setAwaitingCatalogRetry(bool awaiting)
{
  m_awaitingCatalogRetry = awaiting;
}

bool Barrier19PeerHandshake::awaitingCatalogRetry() const
{
  return m_awaitingCatalogRetry;
}

const PeerHandshakeExtensions &Barrier19PeerHandshake::lastResult() const
{
  return m_last;
}

PeerHandshakeStep Barrier19PeerHandshake::consumeServerSideExtensions(
    deskflow::IStream *stream, int16_t minor, const std::string &clientScreenName
)
{
  m_last = PeerHandshakeExtensions{};

  if (minor < 9 || stream == nullptr) {
    m_last.step = PeerHandshakeStep::Complete;
    return m_last.step;
  }

  if (!stream->isReady()) {
    if (!m_awaitingCatalogRetry) {
      m_awaitingCatalogRetry = true;
      m_last.step = PeerHandshakeStep::AwaitMoreData;
      LOG_VERBOSE("waiting for mesh screen catalog after hello");
      return m_last.step;
    }
    m_awaitingCatalogRetry = false;
    m_last.step = PeerHandshakeStep::Complete;
    return m_last.step;
  }

  m_awaitingCatalogRetry = false;
  const auto catalog = deskflow::mesh::tryConsumeClientScreenCatalog(stream, minor);
  if (catalog.consumed && !catalog.hostStableId.isEmpty()) {
    m_last.meshHostStableId = catalog.hostStableId;
    LOG_DEBUG("mesh client \"%s\" hostStableId=%s", clientScreenName.c_str(), qPrintable(catalog.hostStableId));
  }

  m_last.step = PeerHandshakeStep::Complete;
  return m_last.step;
}

} // namespace deskflow::connection