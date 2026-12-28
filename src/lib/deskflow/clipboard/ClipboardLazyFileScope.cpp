/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/clipboard/ClipboardLazyFileScope.h"

#include "deskflow/clipboard/ClipboardOrchestrator.h"

#include <optional>

namespace deskflow::clipboard {

namespace {

thread_local std::optional<bool> t_lazyOverride;

} // namespace

ClipboardLazyFileScope::ClipboardLazyFileScope(bool lazy)
{
  t_lazyOverride = lazy;
}

ClipboardLazyFileScope::~ClipboardLazyFileScope()
{
  t_lazyOverride.reset();
}

bool ClipboardLazyFileScope::effectiveLazyFileClipboard()
{
  if (t_lazyOverride.has_value()) {
    return *t_lazyOverride;
  }
  return ClipboardOrchestrator::lazyFileClipboardEnabled();
}

} // namespace deskflow::clipboard