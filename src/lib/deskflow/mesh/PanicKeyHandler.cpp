/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/mesh/PanicKeyHandler.h"

#include "base/Log.h"
#include "deskflow/ipc/CoreIpc.h"

#include <chrono>

namespace deskflow::mesh {

namespace {
std::int64_t monotonicMs()
{
  using Clock = std::chrono::steady_clock;
  return std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now().time_since_epoch()).count();
}
} // namespace

ConfigurablePanicKeyHandler::ConfigurablePanicKeyHandler()
    : m_panicKey(kKeyEscape),
      m_requiredPresses(2),
      m_windowMs(800),
      m_pressCount(0),
      m_firstPressMs(0)
{
}

void ConfigurablePanicKeyHandler::configure(KeyID panicKey, int requiredPresses, int windowMs)
{
  if (requiredPresses > 0) {
    m_requiredPresses = requiredPresses;
  }
  if (windowMs > 0) {
    m_windowMs = windowMs;
  }
  m_panicKey = panicKey;
  m_pressCount = 0;
  m_firstPressMs = 0;
}

bool ConfigurablePanicKeyHandler::tryConsumeLocalKey(
    KeyID id, KeyModifierMask mask, bool localPhysical, const std::function<void(PanicAction)> &dispatch
)
{
  if (!localPhysical || mask != 0 || id != m_panicKey || !dispatch) {
    return false;
  }

  const std::int64_t now = monotonicMs();
  if (m_pressCount == 0 || now - m_firstPressMs > m_windowMs) {
    m_pressCount = 1;
    m_firstPressMs = now;
  } else {
    ++m_pressCount;
  }

  if (m_pressCount < m_requiredPresses) {
    LOG_INFO("mesh panic: escape press %d/%d (reclaim primary)", m_pressCount, m_requiredPresses);
    dispatch(PanicAction::ReclaimPrimary);
    return true;
  }

  LOG_INFO("mesh panic: escape %d presses — disconnect mesh outbound", m_requiredPresses);
  m_pressCount = 0;
  m_firstPressMs = 0;
  dispatch(PanicAction::DisconnectMeshOutbound);
  return true;
}

bool ConfigurablePanicKeyHandler::onPanicKeyPressed()
{
  ipcSendToClient(QStringLiteral("meshPanic"), QStringLiteral("disconnect"));
  return true;
}

IPanicKeyHandler &defaultPanicKeyHandler()
{
  return static_cast<IPanicKeyHandler &>(defaultConfigurablePanicKeyHandler());
}

ConfigurablePanicKeyHandler &defaultConfigurablePanicKeyHandler()
{
  static ConfigurablePanicKeyHandler handler;
  return handler;
}

} // namespace deskflow::mesh