/*
 * Deskflow-Pro — QSettings-backed @ref IPeerEndpointStore
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/pairing/IPeerEndpointStore.h"

namespace deskflow::common::adapters {

class SettingsPeerEndpointStore final : public deskflow::pairing::IPeerEndpointStore
{
public:
  [[nodiscard]] deskflow::pairing::PeerEndpointSnapshot snapshot() const override;
  void setLastPeerScreenName(const QString &screenName) override;
  void setLastPeerHostAndRecents(const QString &host) override;
  void setLastPeerStableId(const QString &stableId) override;
  void save(bool synchronous) override;
};

[[nodiscard]] deskflow::pairing::IPeerEndpointStore &peerEndpointStore();

} // namespace deskflow::common::adapters