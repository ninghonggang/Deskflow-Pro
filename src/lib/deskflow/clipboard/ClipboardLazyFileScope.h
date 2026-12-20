/*
 * Deskflow-Pro — WP-1B lazy file policy at read boundary
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

namespace deskflow::clipboard {

//! RAII: while active, `effectiveLazyFileClipboard()` returns \p lazy (injected from `Computer`).
class ClipboardLazyFileScope
{
public:
  explicit ClipboardLazyFileScope(bool lazy);
  ~ClipboardLazyFileScope();

  ClipboardLazyFileScope(const ClipboardLazyFileScope &) = delete;
  ClipboardLazyFileScope &operator=(const ClipboardLazyFileScope &) = delete;

  /** Orchestrator static flag, unless a scope is active. */
  static bool effectiveLazyFileClipboard();
};

} // namespace deskflow::clipboard