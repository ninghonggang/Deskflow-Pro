/*
 * Deskflow-Pro — persisted peer host/screen binding (pairing domain port)
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include <QString>
#include <QStringList>

namespace deskflow::pairing {

struct PeerEndpointSnapshot
{
  QString localScreenName;
  QString lastPeerHost;
  QString lastPeerScreenName;
  QString lastPeerStableId;
  QString clientRemoteHost;
  QStringList recentRemoteHosts;

  [[nodiscard]] QString effectivePeerHost() const
  {
    if (!lastPeerHost.isEmpty()) {
      return lastPeerHost;
    }
    return clientRemoteHost;
  }
};

/** QSettings and other stores implement this; core/GUI use via @ref PeerEndpointService. */
class IPeerEndpointStore
{
public:
  virtual ~IPeerEndpointStore() = default;

  [[nodiscard]] virtual PeerEndpointSnapshot snapshot() const = 0;
  virtual void setLastPeerScreenName(const QString &screenName) = 0;
  virtual void setLastPeerHostAndRecents(const QString &host) = 0;
  virtual void setLastPeerStableId(const QString &stableId) = 0;
  virtual void save(bool synchronous) = 0;
};

} // namespace deskflow::pairing