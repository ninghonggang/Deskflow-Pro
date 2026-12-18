/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/mesh/MeshHostStateRegistry.h"

#include <atomic>

namespace deskflow::mesh {

namespace {
std::atomic<bool> g_screensaverActive{false};
std::atomic<bool> g_inputLocked{false};
} // namespace

void MeshHostStateRegistry::setScreensaverActive(bool active)
{
  g_screensaverActive.store(active, std::memory_order_relaxed);
}

bool MeshHostStateRegistry::screensaverActive()
{
  return g_screensaverActive.load(std::memory_order_relaxed);
}

void MeshHostStateRegistry::setInputLocked(bool locked)
{
  g_inputLocked.store(locked, std::memory_order_relaxed);
}

bool MeshHostStateRegistry::inputLocked()
{
  return g_inputLocked.load(std::memory_order_relaxed);
}

} // namespace deskflow::mesh