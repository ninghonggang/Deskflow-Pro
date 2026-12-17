/*
 * Deskflow-Pro — active primary follows cursor (Phase 3b)
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include <QString>

namespace deskflow::mesh {

/** Tracks which screen name currently owns keyboard/mouse capture in a peer group. */
class IInputRouter
{
public:
  virtual ~IInputRouter() = default;

  [[nodiscard]] virtual QString activePrimaryScreen() const = 0;

  /** Cursor entered screenName on the machine that hosts that screen (local or via layout). */
  virtual void onActiveScreenChanged(const QString &screenName) = 0;
};

} // namespace deskflow::mesh