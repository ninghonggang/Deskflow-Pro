/*
 * Deskflow-Pro — WP-1B lazy file policy at read boundary
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

namespace deskflow::clipboard {

//! RAII: while active, `effectiveLazyFileClipboard()` returns \p lazy (from `Computer` policy); otherwise false.
//! Outside an active scope the effective flag is false (no Orchestrator fallback).
class ClipboardLazyFileScope
{
public:
  explicit ClipboardLazyFileScope(bool lazy);
  ~ClipboardLazyFileScope();

  ClipboardLazyFileScope(const ClipboardLazyFileScope &) = delete;
  ClipboardLazyFileScope &operator=(const ClipboardLazyFileScope &) = delete;

  /** Thread-local scope override, else ClipboardOrchestrator lazy file policy. */
  static bool effectiveLazyFileClipboard();
};

} // namespace deskflow::clipboard