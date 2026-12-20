/*
 * Deskflow-Pro — configurable panic key (M4 / W-04)
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/KeyTypes.h"
#include "deskflow/mesh/IPanicKeyHandler.h"

#include <cstdint>
#include <functional>

namespace deskflow::mesh {

enum class PanicAction { ReclaimPrimary, DisconnectMeshOutbound };

class ConfigurablePanicKeyHandler final : public IPanicKeyHandler
{
public:
  ConfigurablePanicKeyHandler();

  void configure(KeyID panicKey, int requiredPresses, int windowMs);

  /** @return true if the key was consumed locally (do not relay). */
  bool tryConsumeLocalKey(
      KeyID id, KeyModifierMask mask, bool localPhysical, const std::function<void(PanicAction)> &dispatch
  );

  bool onPanicKeyPressed() override;

private:
  KeyID m_panicKey;
  int m_requiredPresses;
  int m_windowMs;
  int m_pressCount;
  std::int64_t m_firstPressMs;
};

[[nodiscard]] IPanicKeyHandler &defaultPanicKeyHandler();
ConfigurablePanicKeyHandler &defaultConfigurablePanicKeyHandler();

} // namespace deskflow::mesh