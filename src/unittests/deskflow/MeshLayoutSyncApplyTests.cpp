/*
 * Deskflow-Pro
 */

#include "base/Log.h"
#include "common/LogLevel.h"
#include "deskflow/mesh/LayoutJsonCodec.h"
#include "deskflow/mesh/MeshLayoutSyncApply.h"
#include "deskflow/mesh/MeshLayoutSyncPolicy.h"

#include <QtTest/QtTest>

using namespace deskflow::mesh;

namespace {

class MemoryLayoutStore final : public ILayoutStore
{
public:
  [[nodiscard]] std::optional<ScreenLayout> currentLayout() const override
  {
    return m_layout;
  }

  [[nodiscard]] quint64 revision() const override
  {
    return m_layout.has_value() ? m_layout->revision : 0;
  }

  void applyAuthorityLayout(const ScreenLayout &layout) override
  {
    m_layout = layout;
  }

  void clear() override
  {
    m_layout.reset();
  }

  std::optional<ScreenLayout> m_layout;
};

ScreenLayout sampleLayout(LayoutEditSource source, quint64 modifiedAt, quint64 revision)
{
  ScreenLayout layout;
  layout.editSource = source;
  layout.modifiedAtUtcMs = modifiedAt;
  layout.revision = revision;
  layout.authorityStableId = QStringLiteral("auth-1");
  ScreenPlacement a;
  a.kind = ScreenPlacementKind::MeshComputer;
  a.screenName = QStringLiteral("A");
  a.virtualRect = QRect(0, 0, 10, 10);
  ScreenPlacement b;
  b.kind = ScreenPlacementKind::MeshComputer;
  b.screenName = QStringLiteral("B");
  b.virtualRect = QRect(10, 0, 10, 10);
  layout.placements = {a, b};
  return layout;
}

} // namespace

class MeshLayoutSyncApplyTests : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void initTestCase()
  {
    static Log log;
    log.setFilter(LogLevel::Level::Error);
  }

  void applyAuthorityRoundTripThroughStore();
  void mergeAcceptsStrongerIncoming();
  void mergeKeepsLocalWhenStronger();
};

void MeshLayoutSyncApplyTests::applyAuthorityRoundTripThroughStore()
{
  MemoryLayoutStore store;
  const auto layout = sampleLayout(LayoutEditSource::Manual, 42, 7);
  store.applyAuthorityLayout(layout);
  QVERIFY(store.currentLayout().has_value());
  const auto roundTrip = LayoutJsonCodec::parse(LayoutJsonCodec::serialize(*store.currentLayout()));
  QVERIFY(roundTrip.has_value());
  QCOMPARE(roundTrip->revision, layout.revision);
  QCOMPARE(roundTrip->editSource, layout.editSource);
  QCOMPARE(roundTrip->modifiedAtUtcMs, layout.modifiedAtUtcMs);
  QCOMPARE(roundTrip->placements.size(), layout.placements.size());
}

void MeshLayoutSyncApplyTests::mergeAcceptsStrongerIncoming()
{
  MemoryLayoutStore store;
  store.m_layout = sampleLayout(LayoutEditSource::Default, 100, 1);
  const auto incoming = sampleLayout(LayoutEditSource::Manual, 50, 2);
  const auto result = mergeIncomingLayoutJson(LayoutJsonCodec::serialize(incoming), store, nullptr);
  QCOMPARE(result.decision, LayoutSyncDecision::AcceptIncoming);
  QVERIFY(result.effectiveLayoutValid);
  QCOMPARE(store.currentLayout()->revision, incoming.revision);
}

void MeshLayoutSyncApplyTests::mergeKeepsLocalWhenStronger()
{
  MemoryLayoutStore store;
  store.m_layout = sampleLayout(LayoutEditSource::Manual, 200, 5);
  const auto incoming = sampleLayout(LayoutEditSource::Manual, 100, 99);
  const auto result = mergeIncomingLayoutJson(LayoutJsonCodec::serialize(incoming), store, nullptr);
  QCOMPARE(result.decision, LayoutSyncDecision::KeepLocal);
  QCOMPARE(store.currentLayout()->revision, quint64(5));
  QVERIFY(result.effectiveLayoutValid);
  QCOMPARE(result.effectiveLayout.revision, quint64(5));
}

QTEST_MAIN(MeshLayoutSyncApplyTests)
#include "MeshLayoutSyncApplyTests.moc"