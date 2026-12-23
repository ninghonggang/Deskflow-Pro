/*
 * Deskflow-Pro — switch gating strategies (M3 / W-02)
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include <cstdint>

namespace deskflow::mesh::input {

struct SwitchEvaluationContext
{
  uint32_t cornerMask = 0;
  int32_t cornerSize = 0;
  /** Hot-corner bits for the active cursor position. */
  uint32_t activeCornerBits = 0;
  bool lockedToComputer = false;
  /** Set when switching via hotkey / INSW / switchToScreen (bypasses corner/fullscreen gates). */
  bool explicitSwitch = false;
  bool activeAppFullScreen = false;
  bool activeAppMaximized = false;
  /** When true, block leaving the screen while the foreground app is fullscreen. */
  bool preventSwitchWhenFullScreen = true;
  /** When true, block leaving while the foreground window fills the visible frame (zoom). */
  bool preventSwitchWhenMaximized = false;
};

class SwitchCondition
{
public:
  virtual ~SwitchCondition() = default;
  /** @return true if switching should be prevented. */
  [[nodiscard]] virtual bool preventsSwitch(const SwitchEvaluationContext &ctx) const = 0;
};

/** Deskflow hot-corner gate (blocks switch when cursor is in a configured corner). */
class CornerSwitchCondition final : public SwitchCondition
{
public:
  [[nodiscard]] bool preventsSwitch(const SwitchEvaluationContext &ctx) const override;
};

using CornerJumpZoneCondition = CornerSwitchCondition;

class LockToComputerSwitchCondition final : public SwitchCondition
{
public:
  [[nodiscard]] bool preventsSwitch(const SwitchEvaluationContext &ctx) const override;
};

class FullScreenSwitchCondition final : public SwitchCondition
{
public:
  [[nodiscard]] bool preventsSwitch(const SwitchEvaluationContext &ctx) const override;
};

class MaximizedSwitchCondition final : public SwitchCondition
{
public:
  [[nodiscard]] bool preventsSwitch(const SwitchEvaluationContext &ctx) const override;
};

} // namespace deskflow::mesh::input