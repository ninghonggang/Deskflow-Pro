/*
 * Deskflow-Pro — mesh layout conflict resolution (pairing sync)
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/mesh/ScreenLayout.h"

#include <optional>

namespace deskflow::mesh {

enum class LayoutSyncDecision : quint8
{
  /** Keep local layout; peer should accept our payload. */
  KeepLocal = 0,
  /** Replace local with incoming. */
  AcceptIncoming = 1,
  /** Same winning record; only align metadata if needed. */
  AlreadyAligned = 2,
};

/** Compare layouts for sync (manual beats default; then modifiedAt; then revision). */
[[nodiscard]] int compareLayoutPrecedence(const ScreenLayout &a, const ScreenLayout &b);

[[nodiscard]] LayoutSyncDecision decideLayoutSync(const std::optional<ScreenLayout> &local,
                                                   const ScreenLayout &incoming);

[[nodiscard]] ScreenLayout normalizeWinner(const ScreenLayout &winner);

} // namespace deskflow::mesh