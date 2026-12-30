/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/pairing/PeerEndpointService.h"

#include "deskflow/mesh/MeshGroupRegistryBuilder.h"
#include "deskflow/pairing/PairingGroupKey.h"

#include <QString>

namespace deskflow::pairing {

PeerEndpointService::PeerEndpointService(IPeerEndpointStore &store, const deskflow::mesh::ILocalAddressProbe &localProbe)
    : m_store(store), m_localProbe(localProbe)
{
}

bool PeerEndpointService::isLocalPeerHost(const QString &host) const
{
  return deskflow::mesh::MeshGroupRegistryBuilder::isLocalPeerHost(host.trimmed(), m_localProbe);
}

bool PeerEndpointService::recordInboundPeerScreen(const QString &peerScreenName)
{
  if (!hasConfiguredGroupKey()) {
    return false;
  }
  const QString peerScreen = peerScreenName.trimmed();
  const QString localName = m_store.snapshot().localScreenName.trimmed();
  if (peerScreen.isEmpty() || peerScreen.compare(localName, Qt::CaseInsensitive) == 0) {
    return false;
  }
  const QString prior = m_store.snapshot().lastPeerScreenName.trimmed();
  if (!prior.isEmpty() && prior.compare(peerScreen, Qt::CaseInsensitive) == 0) {
    return false;
  }
  m_store.setLastPeerScreenName(peerScreen);
  m_store.save(false);
  return true;
}

bool PeerEndpointService::applyPeerEndpoint(
    const QString &screenName, const QString &host, const quint16 port,
    const std::function<bool(const QString &)> &isExpectedPeerScreen
)
{
  (void)port;
  const QString trimmedHost = host.trimmed();
  if (trimmedHost.isEmpty() || isLocalPeerHost(trimmedHost) || !isExpectedPeerScreen(screenName)) {
    return false;
  }
  const QString localName = m_store.snapshot().localScreenName.trimmed();
  if (screenName.compare(localName, Qt::CaseInsensitive) == 0) {
    return false;
  }
  const QString trimmedScreen = screenName.trimmed();
  const QString priorScreen = m_store.snapshot().lastPeerScreenName.trimmed();
  bool pairingUpdated = false;
  if (!trimmedScreen.isEmpty() && trimmedScreen.compare(localName, Qt::CaseInsensitive) != 0 &&
      (priorScreen.isEmpty() || priorScreen.compare(trimmedScreen, Qt::CaseInsensitive) != 0)) {
    m_store.setLastPeerScreenName(trimmedScreen);
    pairingUpdated = true;
  }

  const QString prior = m_store.snapshot().lastPeerHost.trimmed();
  if (prior == trimmedHost) {
    if (pairingUpdated) {
      m_store.save(false);
      qInfo("mesh peer screen name updated: %s @ %s", qPrintable(trimmedScreen), qPrintable(trimmedHost));
      return true;
    }
    return false;
  }
  m_store.setLastPeerHostAndRecents(trimmedHost);
  m_store.save(false);
  qInfo("mesh peer endpoint updated: %s @ %s (was %s)", qPrintable(screenName), qPrintable(trimmedHost),
        qPrintable(prior.isEmpty() ? QStringLiteral("—") : prior));
  return true;
}

void PeerEndpointService::setLastPeerStableId(const QString &stableId)
{
  m_store.setLastPeerStableId(stableId);
  m_store.save(true);
}

void PeerEndpointService::recordOutboundDiscoveredHost(const QString &host)
{
  const QString trimmed = host.trimmed();
  if (trimmed.isEmpty() || isLocalPeerHost(trimmed)) {
    return;
  }
  if (m_store.snapshot().lastPeerHost == trimmed) {
    return;
  }
  m_store.setLastPeerHostAndRecents(trimmed);
  m_store.save(false);
  qInfo("mesh outbound: discovered peer at %s", qPrintable(trimmed));
}

} // namespace deskflow::pairing