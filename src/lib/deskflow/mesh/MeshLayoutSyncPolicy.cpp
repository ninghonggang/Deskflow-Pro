/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/mesh/MeshLayoutSyncPolicy.h"

namespace deskflow::mesh {

namespace {

int sourceRank(LayoutEditSource source)
{
  return source == LayoutEditSource::Manual ? 1 : 0;
}

} // namespace

int compareLayoutPrecedence(const ScreenLayout &a, const ScreenLayout &b)
{
  const int rankA = sourceRank(a.editSource);
  const int rankB = sourceRank(b.editSource);
  if (rankA != rankB) {
    return rankA > rankB ? -1 : 1;
  }

  if (a.modifiedAtUtcMs != b.modifiedAtUtcMs) {
    return a.modifiedAtUtcMs > b.modifiedAtUtcMs ? -1 : 1;
  }

  if (a.revision != b.revision) {
    return a.revision > b.revision ? -1 : 1;
  }

  return 0;
}

LayoutSyncDecision decideLayoutSync(const std::optional<ScreenLayout> &local, const ScreenLayout &incoming)
{
  if (!local.has_value() || (local->revision == 0 && local->placements.isEmpty())) {
    return LayoutSyncDecision::AcceptIncoming;
  }

  const int cmp = compareLayoutPrecedence(*local, incoming);
  if (cmp < 0) {
    return LayoutSyncDecision::KeepLocal;
  }
  if (cmp > 0) {
    return LayoutSyncDecision::AcceptIncoming;
  }
  return LayoutSyncDecision::AlreadyAligned;
}

ScreenLayout normalizeWinner(const ScreenLayout &winner)
{
  ScreenLayout out = winner;
  if (out.modifiedAtUtcMs == 0) {
    out.modifiedAtUtcMs = 1;
  }
  return out;
}

} // namespace deskflow::mesh