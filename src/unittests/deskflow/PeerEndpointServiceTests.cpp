/*
 * Deskflow-Pro
 */

#include "deskflow/mesh/ILocalAddressProbe.h"
#include "deskflow/pairing/IPeerEndpointStore.h"
#include "deskflow/pairing/PeerEndpointService.h"

#include <QObject>
#include <QTest>

namespace {

class StubLocalProbe final : public deskflow::mesh::ILocalAddressProbe
{
public:
  [[nodiscard]] bool isLocalHost(const QString &host) const override
  {
    return host == QStringLiteral("127.0.0.1") || host.compare(QStringLiteral("localhost"), Qt::CaseInsensitive) == 0;
  }
};

class MemoryPeerEndpointStore final : public deskflow::pairing::IPeerEndpointStore
{
public:
  [[nodiscard]] deskflow::pairing::PeerEndpointSnapshot snapshot() const override
  {
    return m_snapshot;
  }

  void setLastPeerScreenName(const QString &screenName) override
  {
    m_snapshot.lastPeerScreenName = screenName;
  }

  void setLastPeerHostAndRecents(const QString &host) override
  {
    m_snapshot.lastPeerHost = host;
    m_snapshot.recentRemoteHosts.removeAll(host);
    m_snapshot.recentRemoteHosts.prepend(host);
  }

  void setLastPeerStableId(const QString &stableId) override
  {
    m_snapshot.lastPeerStableId = stableId;
  }

  void save(bool) override
  {
    ++m_saveCount;
  }

  deskflow::pairing::PeerEndpointSnapshot m_snapshot;
  int m_saveCount = 0;
};

} // namespace

class PeerEndpointServiceTests : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void applyPeerEndpoint_updatesHost();
  void applyPeerEndpoint_rejectsLocalHost();
};

void PeerEndpointServiceTests::applyPeerEndpoint_updatesHost()
{
  MemoryPeerEndpointStore store;
  store.m_snapshot.localScreenName = QStringLiteral("MacA");
  StubLocalProbe probe;
  deskflow::pairing::PeerEndpointService service(store, probe);

  const bool changed = service.applyPeerEndpoint(
      QStringLiteral("WinB"), QStringLiteral("192.168.1.10"), 24800, [](const QString &) { return true; }
  );
  QVERIFY(changed);
  QCOMPARE(store.m_snapshot.lastPeerHost, QStringLiteral("192.168.1.10"));
  QVERIFY(store.m_saveCount >= 1);
}

void PeerEndpointServiceTests::applyPeerEndpoint_rejectsLocalHost()
{
  MemoryPeerEndpointStore store;
  store.m_snapshot.localScreenName = QStringLiteral("MacA");
  StubLocalProbe probe;
  deskflow::pairing::PeerEndpointService service(store, probe);

  QVERIFY(!service.applyPeerEndpoint(
      QStringLiteral("WinB"), QStringLiteral("127.0.0.1"), 24800, [](const QString &) { return true; }
  ));
}

QTEST_MAIN(PeerEndpointServiceTests)
#include "PeerEndpointServiceTests.moc"